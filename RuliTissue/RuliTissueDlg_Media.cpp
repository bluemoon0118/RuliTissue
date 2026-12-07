#include "pch.h"
#include "RuliTissueDlgShared.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// 메인 창 - 재생 · 미리보기 · 스크린샷: 내장 플레이어(들어가기 / 나가기 · 이어 보기 · 재생 기록), 카드 미리보기 재생, 패키지 팝업, [월] 보기 재생,
//  미리보기 영상 만들기 대기열, 스크린샷 추출 대기열 · 스크린샷 줄
//  (CRuliTissueDlg 를 주제별 .cpp 로 나눈 것 - 선언은 RuliTissueDlg.h)

void CRuliTissueDlg::UpdatePlayInfo()
{
	if (!m_playInfo.GetSafeHwnd())
		return;
	m_playInfo.Invalidate(FALSE);   // OnDrawItem 이 지금 영상(m_curItem)의 재생 기록을 그림
}

void CRuliTissueDlg::RecordPlay(int idx)
{
	if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()))
		return;
	VideoItem& v = m_lib.items[idx];
	if (v.pending)
		return;   // 정보 저장 전 임시 항목은 기록하지 않음 (DB 에 영상 줄이 없음)
	SYSTEMTIME st = {};
	::GetLocalTime(&st);
	CString now;
	now.Format(L"%04d-%02d-%02d %02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
	++v.playCount;
	v.lastPlayed = now;
	const int count = v.playCount;
	for (size_t s : m_lib.PartSiblings(static_cast<size_t>(idx)))   // 분할 영상: 묶음 전체 1회
	{
		m_lib.items[s].playCount = count;
		m_lib.items[s].lastPlayed = now;
	}
	UpdatePlayInfo();
	// 카드 아래 재생 횟수 · [리스트] [재생] 열을 저장 전에 바로 그림 (저장이 1초쯤 걸림)
	m_grid.Invalidate(FALSE);
	m_grid.UpdateWindow();
	if (VideoListActive())
	{
		m_list.Invalidate(FALSE);
		m_list.UpdateWindow();
	}
	m_lib.Save();   // [재생] 열
}

void CRuliTissueDlg::ClearPlayRecords(const std::vector<int>& items)
{
	bool changed = false;
	for (int idx : items)
	{
		if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()))
			continue;
		std::vector<size_t> group = m_lib.PartSiblings(static_cast<size_t>(idx));
		group.push_back(static_cast<size_t>(idx));
		for (size_t g : group)
		{
			VideoItem& v = m_lib.items[g];
			if (v.playCount != 0 || !v.lastPlayed.IsEmpty())
			{
				v.playCount = 0;
				v.lastPlayed.Empty();
				changed = true;
			}
		}
	}
	if (!changed)
		return;
	UpdatePlayInfo();
	// 카드 아래 재생 횟수 · [리스트] [재생] 열을 저장 전에 바로 그림 (저장이 1초쯤 걸림)
	m_grid.Invalidate(FALSE);
	m_grid.UpdateWindow();
	if (VideoListActive())
	{
		m_list.Invalidate(FALSE);
		m_list.UpdateWindow();
	}
	m_lib.Save();
}

void CRuliTissueDlg::OnVideoClearPlay()
{
	const int idx = GetSelectedItem();
	if (idx >= 0)
		ClearPlayRecords({ idx });
}

void CRuliTissueDlg::OnVideoClearPlayChecked()
{
	std::vector<int> list;
	for (size_t i = 0; i < m_lib.items.size() && !m_videoChecked.empty(); ++i)
		if (IsItemChecked(static_cast<int>(i)))
			list.push_back(static_cast<int>(i));
	if (list.empty())
		return;
	CString msg;
	msg.Format(L"체크한 영상 %d개의 재생 기록(재생 횟수 · 마지막 재생)을 지울까요?", static_cast<int>(list.size()));
	if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION) == IDYES)
		ClearPlayRecords(list);
}

void CRuliTissueDlg::OnVideoPlayExternal()
{
	const int idx = GetSelectedItem();
	if (idx < 0 || IsItemOffline(idx))
		return;
	if (!::PathFileExistsW(m_lib.items[idx].path))
	{
		AfxMessageBox(L"파일이 존재하지 않습니다.\n[새로고침]으로 목록을 갱신하세요.", MB_ICONWARNING);
		return;
	}
	OpenExternal(idx);
}

bool CRuliTissueDlg::BuiltinPlayerEnabled() const
{
	return AfxGetApp()->GetProfileInt(L"Settings", L"BuiltinPlayer", 0) != 0;
}

CString CRuliTissueDlg::ResumeKey(const CString& path)
{
	// 영상 경로(소문자)의 FNV-1a 해시 - 레지스트리 PlayerResume\<해시> = 마지막 위치(초)
	CString p = path;
	p.MakeLower();
	unsigned int h = 2166136261u;
	for (int i = 0; i < p.GetLength(); ++i)
	{
		h ^= static_cast<unsigned int>(p[i]);
		h *= 16777619u;
	}
	CString k;
	k.Format(L"%08X", h);
	return k;
}

double CRuliTissueDlg::LoadResume(const CString& path)
{
	if (!AfxGetApp()->GetProfileInt(L"Settings", L"PlayerResumeOn", 1))
		return 0.0;   // 설정 [플레이어] 이어서 재생 꺼짐: 늘 처음부터
	const CString s = AfxGetApp()->GetProfileString(L"PlayerResume", ResumeKey(path), L"");
	return s.IsEmpty() ? 0.0 : _wtof(s);
}

void CRuliTissueDlg::SaveResume(int idx, double pos, double dur)
{
	if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()))
		return;
	if (!AfxGetApp()->GetProfileInt(L"Settings", L"PlayerResumeOn", 1))
		return;   // 이어서 재생 꺼짐: 저장하지 않음
	const CString key = ResumeKey(m_lib.items[idx].path);
	// 10초 넘게 봤고 끝나기 20초 전이면 저장 (처음 · 끝까지 본 영상은 지움 → 다음에 처음부터)
	if (dur > 60.0 && pos > 10.0 && pos < dur - 20.0)
	{
		CString v;
		v.Format(L"%.1f|%.1f", pos, dur);   // 위치|길이 (길이는 홈 [이어 보기] 진행 막대 - LoadResume 은 앞 숫자만 읽음)
		AfxGetApp()->WriteProfileString(L"PlayerResume", key, v);
	}
	else
		AfxGetApp()->WriteProfileString(L"PlayerResume", key, nullptr);
}

void CRuliTissueDlg::EnterPlayer(int idx)
{
	if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()))
		return;
	CommitDetails();
	if (!m_player.GetSafeHwnd())
	{
		if (!m_player.Create(this, IDC_PLAYER_VIEW))
		{
			OpenExternal(idx);
			return;
		}
		m_player.onBack = [this]()
		{
			const bool home = m_homeReturn;   // 홈에서 재생했으면 홈으로 돌아감
			ExitPlayer();
			if (home)
				ShowHome(true, true);
		};
		m_player.onPlayCounted = [this]() { RecordPlay(m_playerItem); };   // 누적 1분 또는 길이 10% 재생 = 1회
		m_player.onDocked = [this]()
		{
			// 전체 화면에서 돌아옴: 원래 자리로 (MoveCtrl 이 같은 자리라고 건너뛰지 않게 기억한 자리를 지움)
			m_ctrlRects.erase(IDC_PLAYER_VIEW);
			CRect c;
			GetClientRect(&c);
			LayoutControls(c.Width(), c.Height());
		};
	}
	if (m_playerOn && m_playerItem >= 0)
		SaveResume(m_playerItem, m_player.Position(), m_player.Duration());   // 재생 중 다른 영상: 앞 영상 위치 저장
	const VideoItem& v = m_lib.items[idx];
	CString title = v.code;
	if (!title.IsEmpty())
		title += L"   ";
	title += v.title.IsEmpty() ? v.FileName() : v.title;
	m_playerItem = idx;
	if (!m_playerOn)
	{
		m_playerOn = true;
		m_ctrlRects.erase(IDC_PLAYER_VIEW);
		m_player.ShowWindow(SW_SHOW);
		UpdateLeftPane();   // 다시 배치 → 플레이어를 격자 자리에 놓고 그 자리의 컨트롤을 숨김 (ApplyPlayerPane)
	}
	if (!m_player.Open(v.path, title, LoadResume(v.path)))
	{
		ExitPlayer();
		AfxMessageBox(L"내장 플레이어로 열지 못했습니다.", MB_ICONWARNING);
		return;
	}
	m_player.SetFocus();
}

void CRuliTissueDlg::ExitPlayer()
{
	if (!m_playerOn)
		return;
	SaveResume(m_playerItem, m_player.Position(), m_player.Duration());
	m_player.Close();
	m_playerOn = false;
	m_homeReturn = false;
	m_player.ShowWindow(SW_HIDE);
	for (HWND h : m_playerHidden)
		if (::IsWindow(h))
			::ShowWindow(h, SW_SHOWNA);
	m_playerHidden.clear();
	UpdateLeftPane();   // 탭 · 보기 상태대로 다시 보이기 / 숨기기 + 배치
	if (IsActorGridMode())
		m_actorGrid.SetFocus();
	else if (IsCategoryListMode())
		m_catGrid.SetFocus();
	else if (VideoListActive())
		m_list.SetFocus();
	else
		m_grid.SetFocus();
}

void CRuliTissueDlg::ApplyPlayerPane()
{
	if (!m_playerOn || !m_player.GetSafeHwnd() || m_player.GetParent() != this)
		return;
	CRect pane;
	m_player.GetWindowRect(&pane);
	pane.InflateRect(1, 1);
	for (CWnd* w = GetWindow(GW_CHILD); w; w = w->GetWindow(GW_HWNDNEXT))
	{
		const HWND h = w->GetSafeHwnd();
		if (h == m_player.GetSafeHwnd() || !w->IsWindowVisible())
			continue;
		CRect r;
		w->GetWindowRect(&r);
		if (r.IsRectEmpty())
			continue;
		CRect u;
		u.UnionRect(pane, r);
		if (u != pane)
			continue;   // 플레이어 자리 안에 다 들어가는 컨트롤만 (상세 화면 · 아래 버튼 줄은 그대로)
		w->ShowWindow(SW_HIDE);
		if (std::find(m_playerHidden.begin(), m_playerHidden.end(), h) == m_playerHidden.end())
			m_playerHidden.push_back(h);
	}
}

int CRuliTissueDlg::ShotQueuePos(const CString& path) const
{
	int pos = 0;
	for (const ShotJob& j : m_shotQueue)
	{
		++pos;
		if (j.path.CompareNoCase(path) == 0)
			return pos;
	}
	return 0;
}

void CRuliTissueDlg::UpdateShotTitle()
{
	if (!m_shotBusy)
	{
		SetWindowText(m_shotTitleBase);
		return;
	}
	CString t;
	t.Format(L"%s  -  스크린샷 추출 중 (%d / %d)", static_cast<LPCWSTR>(m_shotTitleBase), m_shotDone, m_shotTotal);
	if (!m_shotQueue.empty())
	{
		CString q;
		q.Format(L" · 대기 %d", static_cast<int>(m_shotQueue.size()));
		t += q;
	}
	SetWindowText(t);
}

void CRuliTissueDlg::StartNextShot()
{
	if (m_shotThread.joinable())
		m_shotThread.join();
	if (m_shotQueue.empty())
	{
		// 모두 끝남
		m_shotBusy = false;
		m_shotVideoPath.Empty();
		UpdateShotTitle();
		InvalidateShotCards();
		return;
	}
	const ShotJob job = m_shotQueue.front();
	m_shotQueue.pop_front();
	m_shotBusy = true;
	m_shotCancel = false;
	m_shotVideoPath = job.path;
	m_shotDone = 0;
	m_shotTotal = job.count;
	UpdateShotTitle();
	InvalidateShotCards();   // 진행 표시 · 대기 순번
	const HWND hwnd = GetSafeHwnd();
	const CString path = job.path;
	const int count = job.count;
	const CString folder = job.folder;
	std::atomic<bool>* cancel = &m_shotCancel;   // 창이 닫힐 때 OnDestroy 가 스레드를 기다리므로 유효
	m_shotThread = std::thread([hwnd, path, count, folder, cancel]()
	{
		ShotResult* r = new ShotResult(ExtractScreenshots(path, count, folder, *cancel,
			[hwnd](int done, int total) { ::PostMessageW(hwnd, WM_APP_SHOT_PROGRESS, static_cast<WPARAM>(done), static_cast<LPARAM>(total)); }));
		if (!::PostMessageW(hwnd, WM_APP_SHOT_DONE, 0, reinterpret_cast<LPARAM>(r)))
			delete r;
	});
}

LRESULT CRuliTissueDlg::OnShotProgress(WPARAM wParam, LPARAM lParam)
{
	if (!m_shotBusy)
		return 0;
	m_shotDone = static_cast<int>(wParam);
	m_shotTotal = static_cast<int>(lParam);
	UpdateShotTitle();
	InvalidateShotCards();   // 영상 카드의 진행 표시
	return 0;
}

LRESULT CRuliTissueDlg::OnShotDone(WPARAM, LPARAM lParam)
{
	std::unique_ptr<ShotResult> r(reinterpret_cast<ShotResult*>(lParam));
	if (m_shotThread.joinable())
		m_shotThread.join();
	m_shotThumbs.clear();   // 같은 이름으로 다시 저장했을 수 있음
	m_shotFiles.clear();
	RefreshShotStrip();     // 영상 스크린샷 설정이면 바로 격자에
	StartNextShot();        // 대기열의 다음 영상 (없으면 끝)
	// 끝났을 때 알림 창은 띄우지 않음 (영상을 열지 못한 경우만 알림 - 다음 작업은 이미 시작함)
	if (r && !r->error.IsEmpty())
		AfxMessageBox(CString(::PathFindFileNameW(r->video)) + L"\n\n" + r->error, MB_ICONWARNING);
	return 0;
}

CString CRuliTissueDlg::PreviewFileOf(int idx) const
{
	if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()))
		return CString();
	// <DB 폴더>\previews\<미리보기 키>.mp4 - 키는 영상마다 DB 에 저장 (영상을 옮겨도 그대로)
	return PreviewVideo::GetPreviewDir() + L"\\" + m_lib.PreviewKeyOf(m_lib.items[idx]) + L".mp4";
}

void CRuliTissueDlg::StopPreviewPlayer()
{
	if (m_pPrevPlayer->IsPlaying())
		m_pPrevPlayer->Stop();
	if (m_pNextPlayer->IsPlaying())
		m_pNextPlayer->Stop();
	m_nextHoverItem = -1;
	UpdateGridPartOverlay();   // 파트 칸 글자 창도 숨김
}

void CRuliTissueDlg::CheckPackageHover()
{
	// [패키지]: 카드에 마우스를 0.25초 올려 두면 [격자] 영상 카드(이미지 + 제목 · 발매일 · 메모 · 태그 / 배우 수)를 팝업
	//  - 자리: 패키지 카드 가운데에 겹쳐서 (화면 밖으로 나가면 안쪽으로), 크기: 지금 확대 단계의 [격자] 카드 크기
	//  - 팝업은 마우스를 통과 (아래 패키지 카드가 클릭 · 더블클릭 · 오른쪽 클릭을 받음), 다른 카드로 가거나 벗어나면 닫음
	int g = -1;
	CRect cardScreen;
	{
		CPoint cur;
		::GetCursorPos(&cur);
		GUITHREADINFO gti = { sizeof(gti) };
		const bool inMenu = ::GetGUIThreadInfo(::GetCurrentThreadId(), &gti) && (gti.flags & (GUI_INMENUMODE | GUI_POPUPMENUMODE));
		const bool ok = VideoPortraitActive() && ShowVideoDetail() && !VideoListActive() && !YearViewActive()
			&& m_grid.GetSafeHwnd() && m_grid.IsWindowVisible() && ::GetForegroundWindow() == GetSafeHwnd() && !inMenu;
		if (ok && m_pkgHoverG >= 0 && m_pkgPopup.GetSafeHwnd() && m_pkgPopup.IsWindowVisible())
		{
			// 팝업이 보이는 동안: 마우스가 팝업 안이면 유지 (팝업이 패키지 카드보다 커서 카드 밖이어도) - 패키지 카드가 움직였으면(스크롤) 닫음
			CRect pr, card;
			m_pkgPopup.GetWindowRect(&pr);
			if (pr.PtInRect(cur) && PkgAnchorRect(m_pkgHoverG, card))
			{
				m_grid.ClientToScreen(&card);
				if (card == m_pkgHoverCard)
				{
					const ULONGLONG t = ::GetTickCount64();
					if (t - m_pkgRepaintTick >= 250)
					{
						m_pkgRepaintTick = t;
						m_pkgPopup.Invalidate(FALSE);   // 커버 · 재생 시간을 읽는 중이었으면 다 읽은 뒤 보이게
					}
					return;
				}
			}
		}
		CRect gr;
		if (ok)
			m_grid.GetWindowRect(&gr);
		if (ok && gr.PtInRect(cur))
		{
			CPoint pt = cur;
			m_grid.ScreenToClient(&pt);
			const int hit = m_grid.HitTest(pt);
			const int row = (hit >= 0) ? GridRowOf(hit) : -1;
			CRect card;
			if (row >= 0 && row < static_cast<int>(m_view.size()) && PkgAnchorRect(hit, card) && card.PtInRect(pt))
			{
				g = hit;
				cardScreen = card;
				m_grid.ClientToScreen(&cardScreen);
			}
		}
	}
	const ULONGLONG now = ::GetTickCount64();
	if (g != m_pkgHoverG || (g >= 0 && cardScreen != m_pkgHoverCard))
	{
		// 다른 카드 (또는 카드 밖 · 스크롤로 움직임): 닫고 다시 기다림
		m_pkgHoverG = g;
		m_pkgHoverCard = cardScreen;
		m_pkgHoverTick = now;
		m_pkgPopup.Hide();
		return;
	}
	if (g < 0 || now < m_pkgHoverTick + 250)
		return;
	if (!m_pkgPopup.GetSafeHwnd())
		return;
	if (!m_pkgPopup.IsWindowVisible())
	{
		m_pkgPopup.ShowCentered(cardScreen, CSize(m_vcardW, m_vcardH));
		m_pkgRepaintTick = now;
	}
	else if (now - m_pkgRepaintTick >= 250)
	{
		m_pkgRepaintTick = now;
		m_pkgPopup.Invalidate(FALSE);   // [격자] 크기 커버 · 재생 시간을 읽는 중이었으면 다 읽은 뒤 보이게
	}
}

int CRuliTissueDlg::PkgPartAt(CPoint pt) const
{
	if (m_pkgHoverG < 0)
		return -1;
	auto it = m_gridParts.find(m_pkgHoverG);
	const CRect img(0, 0, m_vcardW, m_vcardImgH);   // 팝업 카드의 커버 영역 (DrawVideoCard 의 img)
	if (it == m_gridParts.end() || it->second.empty() || !img.PtInRect(pt))
		return -1;
	const int n = static_cast<int>(it->second.size());
	return (std::min)(n - 1, (std::max)(0, static_cast<int>(pt.x * n / (std::max)(1, img.Width()))));
}

void CRuliTissueDlg::OnPkgPopupMouse(UINT msg, CPoint pt)
{
	// [패키지] 팝업 카드: 클릭 = 고르기 (분할 영상은 커버 위 파트 칸의 파트), 더블클릭 = 재생, 오른쪽 클릭 = 영상 메뉴
	const int g = m_pkgHoverG;
	const int row = (g >= 0) ? GridRowOf(g) : -1;
	if (row < 0 || row >= static_cast<int>(m_view.size()))
		return;
	auto select = [&]()
	{
		const int z = PkgPartAt(pt);
		if (z >= 0)
			SelectViewRow(m_gridParts[g][z]);   // 누른 칸의 파트
		else
			GridSetSel(g);
		if (m_grid.GetSafeHwnd())
			m_grid.SetFocus();   // 키보드는 격자로
		m_pkgPopup.Invalidate(FALSE);   // 선택 테두리 · 고른 파트
		m_pkgPartSig = 0;               // 파트 칸 (고른 파트 파란 줄) 다시 그림
	};
	switch (msg)
	{
	case WM_LBUTTONDOWN:
		select();
		break;
	case WM_LBUTTONDBLCLK:
		select();
		GridActivate(g);   // 재생 (분할 영상은 고른 파트)
		break;
	case WM_RBUTTONUP:
	{
		select();
		CPoint sp = pt;
		m_pkgPopup.ClientToScreen(&sp);
		ShowVideoContextMenu(GetSelectedRow(), sp);   // 메뉴가 열리면 팝업은 닫힘 (CheckPackageHover)
		break;
	}
	default:
		break;
	}
}

void CRuliTissueDlg::CheckPkgPreview()
{
	// [패키지] 팝업 카드 커버에 마우스: 미리보기 재생 (팝업의 자식 창 - 커버 영역 크기), 분할 영상은 마우스 아래 파트 (끊김 없이 바꿈)
	//  + 분할 영상 파트 칸 (구분선 · 번호 · 올라간 칸 테두리 · 고른 파트 파란 줄) - 마우스가 kGridPartIdleMs 동안 멈추면 숨김
	const bool vis = VideoPortraitActive() && m_pkgHoverG >= 0 && m_pkgPopup.GetSafeHwnd() && m_pkgPopup.IsWindowVisible() && !IsIconic();
	CPoint cur;
	::GetCursorPos(&cur);
	CPoint pt = cur;
	if (m_pkgPopup.GetSafeHwnd())
		m_pkgPopup.ScreenToClient(&pt);
	const CRect img(0, 0, m_vcardW, m_vcardImgH);
	const bool onCover = vis && img.PtInRect(pt) && !m_pkgPopup.IsFading();   // 나타나는 중(투명 효과)에는 재생 창을 만들지 않음 - 다 나타난 뒤 재생
	const int row = (m_pkgHoverG >= 0) ? GridRowOf(m_pkgHoverG) : -1;
	int item = -1;
	int part = -1;
	if (onCover && row >= 0 && row < static_cast<int>(m_view.size()))
	{
		part = PkgPartAt(pt);
		item = (part >= 0) ? m_view[m_gridParts[m_pkgHoverG][part]] : m_view[row];
	}

	// 파트 칸 글자 창
	{
		const ULONGLONG now = ::GetTickCount64();
		if (cur != m_pkgMouse)
		{
			m_pkgMouse = cur;
			m_pkgMoveTick = now;
		}
		const bool idle = (now - m_pkgMoveTick >= kGridPartIdleMs);
		const int hot = (part >= 0 && !idle) ? part : -1;
		if (hot < 0)
		{
			m_pkgPartHot = -1;
			m_pkgPartSig = 0;
			if (m_pkgPartOverlay.GetSafeHwnd() && m_pkgPartOverlay.IsWindowVisible())
				m_pkgPartOverlay.HideOverlay();
		}
		else
		{
			m_pkgPartHot = hot;
			CRect sr = img;
			m_pkgPopup.ClientToScreen(&sr);
			m_pkgPartOverlay.ShowOver(&m_pkgPopup, sr);   // 팝업에 딸린 창 (팝업 위에 보임)
			const size_t sig = (static_cast<size_t>(m_pkgHoverG + 1) * 1000003u) ^ (static_cast<size_t>(hot + 1) * 7919u) ^ (static_cast<size_t>(GetSelectedRow() + 1) * 31u);
			if (sig != m_pkgPartSig)
			{
				m_pkgPartSig = sig;
				m_pkgPartOverlay.Invalidate(FALSE);
			}
		}
	}

	if (item < 0)
	{
		// m_hoverItem 은 [격자] 미리보기(CheckPreviewHover)와 같이 쓰므로 [패키지] 일 때만 비움
		//  (예전: 늘 비워서 [격자] 에서 매번 "다른 카드" 로 보여 미리보기가 시작되지 않던 것)
		if (m_pkgPreviewOn)
		{
			StopPreviewPlayer();
			m_pkgPreviewOn = false;
			m_hoverItem = -1;
		}
		else if (VideoPortraitActive())
			m_hoverItem = -1;
		return;
	}
	if (m_pkgPreviewOn && m_pPrevPlayer->IsPlaying())
	{
		// 재생 중: 다른 파트로 가면 뒤에서 열어 두고 준비되면 바꿔 끼움
		if (item != m_hoverItem)
			StartNextPart(item);
		else if (m_nextHoverItem >= 0)
		{
			m_pNextPlayer->Stop();
			m_nextHoverItem = -1;
		}
		SwapNextPart();
		return;
	}
	m_pkgPreviewOn = false;
	const ULONGLONG now = ::GetTickCount64();
	if (item == m_hoverItem && now < m_hoverTick)
		return;   // 이 파트는 미리보기가 없거나 열지 못함: 잠시 뒤 다시
	m_hoverItem = item;
	m_hoverTick = now + 1000;
	if (IsSfwMosaic() || IsItemOffline(item))
		return;
	if (m_prevBusy && m_lib.items[item].path.CompareNoCase(m_prevBusyPath) == 0)
		return;   // 만드는 중
	const CString file = PreviewFileOf(item);
	if (!::PathFileExistsW(file))
		return;
	if (m_pPrevPlayer->StartAt(&m_pkgPopup, img, file, RGB(0, 0, 0)))
	{
		m_pkgPreviewOn = true;
		m_hoverTick = now;
	}
	else
		m_hoverTick = now + 60000;
}

void CRuliTissueDlg::UpdateWallOverlay()
{
	// 글자 창을 격자 안쪽(스크롤바 제외) 화면 자리에 맞춰 보이고 다시 그림 (주 창이 최소화 · 숨김이면 숨김)
	if (!VideoWallActive() || !m_grid.GetSafeHwnd() || !m_grid.IsWindowVisible() || IsIconic() || !IsWindowVisible())
	{
		m_wallOverlay.HideOverlay();
		return;
	}
	CRect rc;
	m_grid.GetClientRect(&rc);
	m_grid.ClientToScreen(&rc);
	m_wallOverlay.ShowOver(this, rc);   // 자리 · 크기가 바뀌었을 때만 다시 그림
	// 내용(보이는 칸 · 자리 · 글자)이 바뀌었을 때만 다시 그림 (예전: 0.5초마다 항상)
	size_t sig = 1469598103934665603ULL;
	auto mix = [&sig](size_t v) { sig = (sig ^ v) * 1099511628211ULL; };
	CRect client;
	m_grid.GetClientRect(&client);
	mix(static_cast<size_t>(client.Width()));
	mix(static_cast<size_t>(client.Height()));
	const int count = GridGetCount();
	for (int g = 0; g < count; ++g)
	{
		CRect card, vis;
		if (!m_grid.GetCardRect(g, card) || !vis.IntersectRect(card, client))
			continue;
		const int row = GridRowOf(g);
		if (row < 0 || row >= static_cast<int>(m_view.size()))
			continue;
		const VideoItem& v = m_lib.items[m_view[row]];
		mix(static_cast<size_t>(m_view[row]));
		mix(static_cast<size_t>(card.left) * 131 + static_cast<size_t>(card.top));
		for (const CString* s : { &v.title, &v.actors, &v.release })
			for (int i = 0; i < s->GetLength(); ++i)
				mix(static_cast<size_t>(s->GetAt(i)));
	}
	if (sig != m_wallOverlaySig)
	{
		m_wallOverlaySig = sig;
		if (m_wallOverlay.GetSafeHwnd())
			m_wallOverlay.Invalidate(FALSE);
	}
}

void CRuliTissueDlg::StopWallPlayers()
{
	m_wallPlayers.clear();   // 각 재생 창은 소멸자에서 멈추고 닫힘
	if (m_wallRendererTiles)
	{
		m_wallRenderer.Clear();   // 칸을 모두 닫고 레이어를 비움 (렌더 스레드에서)
		m_wallRendererTiles = false;
	}
	m_wallSelItem = -1;
}

bool CRuliTissueDlg::UseWallRenderer()
{
	// [월 모드] 통합 렌더러를 쓸 수 있는지 (처음 부를 때 만듦). 끄기: 레지스트리 Settings\WallRenderer = 0
	if (!m_wallRendererTried)
		m_wallRendererOn = AfxGetApp()->GetProfileInt(L"Settings", L"WallRenderer", 1) != 0;
	if (!m_wallRendererOn)
		return false;
	if (m_wallRenderer.Failed())
	{
		// 장치 분실(절전 복귀 · 드라이버 갱신 · 원격 데스크톱) 등: 이번 실행 동안 예전 재생 창 방식으로
		TRACE(L"WallRenderer: %s\n", m_wallRenderer.FailReason().GetString());
		m_wallRenderer.Destroy();
		m_wallRendererOn = false;
		m_wallRendererTiles = false;
		return false;
	}
	if (m_wallRenderer.Ready())
		return true;
	if (m_wallRendererTried || !m_grid.GetSafeHwnd())
		return false;
	m_wallRendererTried = true;
	CString err;
	if (!m_wallRenderer.Create(m_grid.GetSafeHwnd(), &err))
	{
		TRACE(L"WallRenderer: %s\n", err.GetString());
		m_wallRendererOn = false;   // 만들 수 없음 (오래된 그래픽 등) → 예전 방식
		return false;
	}
	m_wallRenderer.SetMaxDecode(AfxGetApp()->GetProfileInt(L"Settings", L"WallMaxDecode", 64));   // 동시에 여는 칸 수 상한 (밖의 칸은 커버)
	m_wallRenderer.SetPlaying(m_wallPlaying);
	return true;
}

bool CRuliTissueDlg::PreviewExistsCached(const CString& file)
{
	// 미리보기 파일이 있는지 (5초 동안 기억 - 느린 디스크에서 0.5초마다 UI 가 멈추지 않게)
	CString key = file;
	key.MakeLower();
	const ULONGLONG now = ::GetTickCount64();
	auto it = m_previewExists.find(key);
	if (it != m_previewExists.end() && now - it->second.second < 5000)
		return it->second.first;
	if (m_previewExists.size() > 5000)
		m_previewExists.clear();
	const bool exists = ::PathFileExistsW(file) != FALSE;
	m_previewExists[key] = std::make_pair(exists, now);
	return exists;
}

void CRuliTissueDlg::SyncWallPlayers()
{
	// [월 모드]: 화면에 보이는 칸마다 미리보기가 있으면 격자의 자식 창으로 소리 없이 반복 재생 (개수 제한 없음)
	//  - 분할 영상을 합친 칸은 미리보기가 있는 첫 파트, 연결 안 된 영상 · 만드는 중인 영상 · SFW 옵션이면 재생 안 함
	//  - 자식 창이라 스크롤하면 같이 움직이고(SW_SCROLLCHILDREN), 마우스는 격자가 받음 (HTTRANSPARENT)
	//  - 고른 칸은 재생 창을 안쪽으로 줄여 선택 테두리가 보이게
	const bool on = VideoWallActive() && ShowVideoDetail() && !YearViewActive() && !VideoListActive()
		&& m_grid.GetSafeHwnd() && m_grid.IsWindowVisible() && !IsSfwMosaic();
	if (!on && !(VideoWallActive() && ShowVideoDetail() && !YearViewActive() && !VideoListActive() && m_grid.GetSafeHwnd() && m_grid.IsWindowVisible()))
	{
		// 월 모드가 아님: 재생 창 · 렌더러 칸 · 글자 창 정리
		if (!m_wallPlayers.empty() || m_wallRendererTiles)
			StopWallPlayers();
		m_wallOverlay.HideOverlay();
		return;
	}
	UpdateWallOverlay();   // 글자는 SFW 옵션이어도 표시
	if (!on)
	{
		if (!m_wallPlayers.empty() || m_wallRendererTiles)
			StopWallPlayers();   // SFW: 재생만 안 함
		return;
	}
	const bool useRenderer = UseWallRenderer();   // 통합 렌더러 (안 되면 예전 재생 창)
	if (useRenderer && !m_wallPlayers.empty())
		m_wallPlayers.clear();
	if (!useRenderer)
		m_wallRendererTiles = false;   // 렌더러가 없거나 방금 실패함 (이미 정리됨)
	std::vector<WallTileSpec> specs;
	const int selG = GridGetSel();
	m_wallSelItem = selG;
	CRect client;
	m_grid.GetClientRect(&client);
	std::set<int> keep;
	const int count = GridGetCount();
	for (int g = 0; g < count; ++g)
	{
		CRect card;
		if (!m_grid.GetCardRect(g, card))
			continue;
		CRect vis;
		if (!vis.IntersectRect(card, client))
			continue;   // 화면 밖 칸은 재생하지 않음
		const int row = GridRowOf(g);
		if (row < 0 || row >= static_cast<int>(m_view.size()))
			continue;
		std::vector<int> rows{ row };
		auto pit = m_gridParts.find(g);
		if (pit != m_gridParts.end())
			rows = pit->second;
		int item = -1;
		CString file;
		for (int r : rows)
		{
			if (r < 0 || r >= static_cast<int>(m_view.size()))
				continue;
			const int idx = m_view[r];
			if (IsItemOffline(idx))
				continue;
			if (m_prevBusy && m_lib.items[idx].path.CompareNoCase(m_prevBusyPath) == 0)
				continue;
			const CString f = PreviewFileOf(idx);
			if (PreviewExistsCached(f))
			{
				item = idx;
				file = f;
				break;
			}
		}
		if (item < 0)
			continue;
		CRect pr = card;
		if (g == selG)
			pr.DeflateRect(3, 3);   // 선택 테두리 자리
		keep.insert(item);
		if (useRenderer)
		{
			WallTileSpec spec;
			spec.item = item;
			spec.rc = pr;
			spec.file = file;
			specs.push_back(spec);   // 렌더러가 열고 그림 (멈춘 동안은 새로 열지 않음)
			continue;
		}
		auto it = m_wallPlayers.find(item);
		if (it == m_wallPlayers.end())
		{
			if (!m_wallPlaying)
				continue;   // 멈춘 동안(뒤에 있음 · 스크롤 중)은 새로 열지 않음 - 다시 재생할 때 엶
			auto player = std::make_unique<CPreviewPlayer>();
			if (player->StartAt(&m_grid, pr, file, RGB(0, 0, 0)))
				m_wallPlayers[item] = std::move(player);
		}
		else
			it->second->MoveTo(pr);
	}
	if (useRenderer)
	{
		m_wallRenderer.SetTiles(specs, client.Size());   // 같으면 렌더 스레드를 깨우지 않음
		m_wallRendererTiles = true;
		return;
	}
	for (auto it = m_wallPlayers.begin(); it != m_wallPlayers.end(); )
	{
		if (keep.count(it->first))
			++it;
		else
			it = m_wallPlayers.erase(it);   // 화면 밖으로 나갔거나 목록에서 빠짐
	}
}

bool CRuliTissueDlg::WallShouldPlay()
{
	// 창이 화면에 보이는 동안은 재생 (다른 창에 포커스가 있어도) - 최소화 · 숨김 · 격자가 다른 프로그램 창에 완전히 가려졌을 때만 멈춤
	if (IsIconic() || !IsWindowVisible() || !m_grid.GetSafeHwnd() || !m_grid.IsWindowVisible())
		return false;
	if (::GetTickCount64() < m_wallScrollTick + 300)
		return false;   // 스크롤 중
	// 격자 영역의 3 × 3 점 중 하나라도 이 프로그램의 창(주 창 · 격자 · 글자 겹침 창 · 대화 상자 등)이 맨 위면 보이는 것
	CRect rc;
	m_grid.GetClientRect(&rc);
	m_grid.ClientToScreen(&rc);
	const DWORD myPid = ::GetCurrentProcessId();
	for (int iy = 1; iy <= 3; ++iy)
		for (int ix = 1; ix <= 3; ++ix)
		{
			const POINT pt = { rc.left + rc.Width() * ix / 4, rc.top + rc.Height() * iy / 4 };
			const HWND h = ::WindowFromPoint(pt);
			if (!h)
				continue;   // 화면 밖
			DWORD pid = 0;
			::GetWindowThreadProcessId(h, &pid);
			if (pid == myPid)
				return true;
		}
	return false;   // 모두 다른 프로그램 창에 가려짐 (또는 화면 밖)
}

void CRuliTissueDlg::ApplyWallPlayState(bool play)
{
	m_wallPlaying = play;
	m_wallRenderer.SetPlaying(play);   // 통합 렌더러: 멈추면 읽기 요청을 안 함 (마지막 프레임은 그대로)
	for (auto& kv : m_wallPlayers)
	{
		if (play)
			kv.second->Resume();
		else
			kv.second->Pause();
	}
}

void CRuliTissueDlg::FollowPreviewPopup()
{
	if (!m_pPrevPlayer->IsPlaying())
		return;
	CRect a;
	CRect gr;
	if (m_grid.GetSafeHwnd())
		m_grid.GetWindowRect(&gr);
	if (!CardAnchorOfItem(m_hoverItem, a) || !gr.PtInRect(a.CenterPoint()))
	{
		// 카드가 이 페이지에서 사라졌거나 격자 밖으로 (절반 넘게) 나감: 닫음 (마우스 아래 카드에서 다시)
		StopPreviewPlayer();
		m_hoverItem = -1;
		m_hoverTick = ::GetTickCount64();
		return;
	}
	if (a != m_hoverAnchor)
	{
		m_hoverAnchor = a;
		CRect rcIn = a;
		m_grid.ScreenToClient(&rcIn);
		m_pPrevPlayer->MoveTo(rcIn);   // 격자 자식 창: 카드 자리로
		if (m_pNextPlayer->IsPlaying())
			m_pNextPlayer->MoveTo(rcIn);   // 여는 중인 다음 파트도
	}
}

void CRuliTissueDlg::StartNextPart(int item)
{
	// 분할 영상 파트 바꾸기: 지금 재생 창은 그대로 두고, 같은 자리 바로 뒤에 다음 파트 재생 창을 숨긴 채 엶 (준비되면 SwapNextPart 가 바꿔 끼움)
	if (item == m_nextHoverItem && m_pNextPlayer->IsPlaying())
		return;   // 이미 여는 중
	if (m_pNextPlayer->IsPlaying())
		m_pNextPlayer->Stop();
	m_nextHoverItem = -1;
	const CString file = (item >= 0 && !IsSfwMosaic() && !IsItemOffline(item)
		&& !(m_prevBusy && m_lib.items[item].path.CompareNoCase(m_prevBusyPath) == 0)) ? PreviewFileOf(item) : CString();
	CRect rcIn;
	if (!file.IsEmpty() && ::PathFileExistsW(file) && m_pPrevPlayer->IsPlaying())
	{
		CWnd* parent = m_pPrevPlayer->GetParent();   // 격자 ([격자]) 또는 팝업 카드 ([패키지])
		m_pPrevPlayer->GetWindowRect(&rcIn);
		parent->ScreenToClient(&rcIn);
		if (m_pNextPlayer->StartAt(parent, rcIn, file, RGB(0, 0, 0)))
		{
			m_pNextPlayer->SetWindowPos(&CWnd::wndBottom, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);   // 지금 창 뒤 (보여도 가려짐)
			m_nextHoverItem = item;
			return;
		}
	}
	// 그 파트는 미리보기가 없음 (또는 열지 못함): 예전처럼 닫고 그 파트로 (커버 이미지가 보임)
	StopPreviewPlayer();
	m_hoverItem = item;
	m_hoverTick = ::GetTickCount64();
}

void CRuliTissueDlg::SwapNextPart()
{
	if (m_nextHoverItem < 0 || !m_pNextPlayer->IsPlaying())
		return;
	if (!m_pNextPlayer->IsWindowVisible())
		return;   // 아직 여는 중 (영상이 준비되면 보임 - 지금 창 뒤라 가려져 있음)
	// 준비됨: 지금 창을 닫으면 바로 뒤의 다음 파트가 이어서 보임
	m_pPrevPlayer->Stop();
	std::swap(m_pPrevPlayer, m_pNextPlayer);
	m_hoverItem = m_nextHoverItem;
	m_nextHoverItem = -1;
	m_pPrevPlayer->SetWindowPos(&CWnd::wndBottom, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

int CRuliTissueDlg::PreviewItemAt(CPoint screen, CRect& anchorScreen) const
{
	// 마우스 아래 영상 카드 → 항목 (분할 영상을 합친 카드는 이미지 위 파트 칸의 파트)
	//  anchorScreen = 팝업을 겹칠 곳: 카드 이미지 영역 (팝업은 이 크기 그대로)
	CRect gr;
	m_grid.GetWindowRect(&gr);
	if (!gr.PtInRect(screen))
		return -1;
	CPoint pt = screen;
	m_grid.ScreenToClient(&pt);
	const int g = m_grid.HitTest(pt);
	const int row = (g >= 0) ? GridRowOf(g) : -1;
	CRect card;
	if (row < 0 || row >= static_cast<int>(m_view.size()) || !m_grid.GetCardRect(g, card))
		return -1;
	int viewRow = row;
	// 팝업 기준 = 카드의 이미지 영역 (DrawVideoCard · PartZoneAt 과 같음 - [패키지] 는 카드 전체가 이미지)
	CRect anchor(card.left, card.top, card.right, VideoImageCardActive() ? card.bottom : card.top + m_vcardImgH);
	if (!anchor.PtInRect(pt))
		return -1;   // 이미지 영역 밖(제목 · 정보 줄): 미리보기 대상 아님 (팝업은 이미지 영역에만 뜨므로 바로 닫히며 깜빡이던 것)
	const int z = PartZoneAt(g, card, pt);
	auto it = m_gridParts.find(g);
	if (z >= 0 && it != m_gridParts.end() && z < static_cast<int>(it->second.size()))
		viewRow = it->second[z];   // 분할 영상: 그 파트 칸의 파트 (팝업은 이미지 영역 전체에)
	if (viewRow < 0 || viewRow >= static_cast<int>(m_view.size()))
		return -1;
	anchorScreen = anchor;
	m_grid.ClientToScreen(&anchorScreen);
	return m_view[viewRow];
}

void CRuliTissueDlg::CheckPreviewHover()
{
	// 영상 격자(격자 · 패키지) 카드 이미지에 마우스를 올리면 바로 카드 위에 미리보기 팝업 (미리보기 영상이 있는 카드만)
	//  - 팝업이 보이는 동안: 마우스가 팝업 영역 안이면 유지, 벗어나면 닫음 (같은 카드에서는 다시 띄우지 않음 - 다른 카드로 가야 다시)
	//  - 팝업이 아직 안 보일 때(영상 여는 중): 다른 카드로 가면 취소
	//  - 프로그램이 앞에 없거나 메뉴가 열려 있으면 닫음
	//  - [패키지]: 팝업된 [격자] 카드에서 (CheckPkgPreview)
	if (VideoPortraitActive() || m_pkgPreviewOn)
		return;
	int item = -1;
	CRect cardScreen;
	{
		CPoint cur;
		::GetCursorPos(&cur);
		GUITHREADINFO gti = { sizeof(gti) };
		const bool inMenu = ::GetGUIThreadInfo(::GetCurrentThreadId(), &gti) && (gti.flags & (GUI_INMENUMODE | GUI_POPUPMENUMODE));
		const bool gridOk = ShowVideoDetail() && !VideoListActive() && !YearViewActive() && !VideoWallActive()   // [월 모드]는 칸마다 자동 재생
			&& !VideoPortraitActive()   // [패키지]: 미리보기 대신 [격자] 영상 카드 팝업 (CheckPackageHover)
			&& m_grid.GetSafeHwnd() && m_grid.IsWindowVisible() && ::GetForegroundWindow() == GetSafeHwnd() && !inMenu;
		if (m_pPrevPlayer->IsPlaying() && m_pPrevPlayer->IsWindowVisible())
		{
			// 카드가 움직였으면(휠 스크롤 등) 팝업도 따라감 - 카드가 사라졌거나 격자 밖으로 나가면 닫힘
			FollowPreviewPopup();
			if (m_pPrevPlayer->IsPlaying())
			{
				CRect popup;
				m_pPrevPlayer->GetWindowRect(&popup);
				if (gridOk && popup.PtInRect(cur))
				{
					// 분할 영상을 합친 카드: 팝업 안에서 다른 파트 칸으로 옮기면 그 파트의 미리보기로 바꿈 (다음 확인 때 바로 엶)
					//  다음 파트는 뒤에서 열어 두고 준비되면 바꿔 끼움 (꺼졌다 켜지지 않게)
					CRect a;
					const int part = PreviewItemAt(cur, a);
					if (part >= 0 && a == m_hoverAnchor)
					{
						if (part != m_hoverItem)
							StartNextPart(part);
						else if (m_nextHoverItem >= 0)
						{
							m_pNextPlayer->Stop();   // 보던 파트로 돌아옴: 여는 중이던 다음 파트 취소
							m_nextHoverItem = -1;
						}
					}
					SwapNextPart();
					return;   // 팝업 안: 그대로 재생
				}
			}
			// 팝업 밖: 닫음 - 보던 카드 위면 다시 띄우지 않고(다른 카드로 가야 다시), 다른 카드 위면 그 카드로 다시 띄움
			StopPreviewPlayer();
			const int playing = m_hoverItem;   // 팝업은 m_hoverItem 카드로 열었음
			CRect dummy;
			m_hoverItem = gridOk ? PreviewItemAt(cur, dummy) : -1;
			m_hoverTick = ::GetTickCount64();
			if (m_hoverItem >= 0 && m_hoverItem == playing)
				m_hoverTick += 0x7FFFFFFFFFFFULL;   // 같은 카드에 있는 동안은 다시 열지 않음
			return;
		}
		if (gridOk)
			item = PreviewItemAt(cur, cardScreen);
	}
	if (item != m_hoverItem)
	{
		// 다른 카드 (또는 카드 밖): 팝업 닫고 다음 확인 때 그 카드로
		m_hoverItem = item;
		m_hoverTick = ::GetTickCount64();
		StopPreviewPlayer();
		return;
	}
	if (item < 0 || m_pPrevPlayer->IsPlaying() || ::GetTickCount64() < m_hoverTick)   // 기다리지 않고 바로 (닫은 카드 다시 열지 않기만 m_hoverTick 으로)
		return;
	if (IsSfwMosaic() || IsItemOffline(item))
		return;   // SFW(모자이크) 옵션 · 연결 안 된 영상은 재생하지 않음
	if (m_prevBusy && m_lib.items[item].path.CompareNoCase(m_prevBusyPath) == 0)
		return;   // 만드는 중
	const CString file = PreviewFileOf(item);
	if (!::PathFileExistsW(file))
		return;
	// 카드 이미지 영역에 바로 그림 ([월 모드] 처럼 격자의 자식 창 - 별도 팝업 창 없음, 격자 밖은 잘림)
	//  같은 크기 · 같은 자리 (확대 배율을 따라감, 영상은 비율 유지 - 남는 곳은 검정)
	m_hoverAnchor = cardScreen;   // 이 카드가 움직이면(스크롤 등) 따라감
	CRect rcIn = cardScreen;
	m_grid.ScreenToClient(&rcIn);
	if (!m_pPrevPlayer->StartAt(&m_grid, rcIn, file, RGB(0, 0, 0)))
		m_hoverTick = ::GetTickCount64() + 60000;   // 열지 못하면 이 카드에서는 한동안 다시 시도하지 않음
	else
		m_pPrevPlayer->SetWindowPos(&CWnd::wndBottom, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);   // 도구줄(격자 자식) 아래로 - 스크롤로 겹쳐도 도구줄이 위
}

void CRuliTissueDlg::OnVideoMakePreview()
{
	const int idx = GetSelectedItem();
	if (idx < 0)
		return;
	// 분할 영상: 모든 파트를 한 번에 - 미리보기가 없는 파트만 (모두 있으면 [다시 만들기] = 모든 파트)
	const std::vector<int> parts = SplitPartItems(idx);
	if (parts.size() >= 2)
	{
		std::vector<int> missing;
		for (int p : parts)
			if (!::PathFileExistsW(PreviewFileOf(p)))
				missing.push_back(p);
		QueuePreviews(missing.empty() ? parts : missing);
		return;
	}
	QueuePreviews({ idx });
}

void CRuliTissueDlg::OnVideoMakePreviewChecked()
{
	std::vector<int> items;
	for (size_t i = 0; i < m_lib.items.size(); ++i)
		if (IsItemChecked(static_cast<int>(i)))
			items.push_back(static_cast<int>(i));
	QueuePreviews(items);
}

void CRuliTissueDlg::QueuePreviews(const std::vector<int>& items)
{
	if (items.empty())
		return;
	m_ffmpegPath = PreviewVideo::FindFfmpeg();
	if (m_ffmpegPath.IsEmpty())
	{
		AfxMessageBox(L"ffmpeg.exe 를 찾을 수 없습니다.\n\n"
			L"ffmpeg.exe 를 프로그램(RuliTissue.exe) 폴더에 넣은 뒤 다시 시도하세요.\n"
			L"(프로그램 폴더\\ffmpeg\\bin\\ffmpeg.exe 또는 PATH 에 있어도 됩니다)", MB_ICONINFORMATION);
		return;
	}
	int added = 0, skipped = 0;
	for (int idx : items)
	{
		if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()) || IsItemOffline(idx))
		{
			++skipped;
			continue;
		}
		const CString path = m_lib.items[idx].path;
		bool dup = (m_prevBusy && path.CompareNoCase(m_prevBusyPath) == 0);
		for (const PreviewJob& j : m_prevQueue)
			if (j.path.CompareNoCase(path) == 0)
				dup = true;
		if (dup || !::PathFileExistsW(path))
		{
			++skipped;
			continue;
		}
		m_prevQueue.push_back({ path, PreviewFileOf(idx) });
		++m_prevTotal;
		m_prevStopped = false;   // 멈추는 중에 새로 넣으면 이어서 만듦
		++added;
	}
	if (added == 0)
	{
		if (skipped > 0)
			AfxMessageBox(L"미리보기를 만들 영상이 없습니다.\n(연결 안 된 영상 · 파일이 없는 영상 · 이미 만드는 중인 영상은 건너뜀)", MB_ICONINFORMATION);
		return;
	}
	if (!m_prevBusy)
		StartNextPreview();
	else
		UpdatePreviewStatus();
}

void CRuliTissueDlg::MakeAllPreviews(CWnd* parent, bool regen)
{
	// 미리보기가 없는 영상만 (연결 안 된 영상 · 파일 없는 영상 · 이미 대기 중이거나 만드는 중인 영상은 빼고)
	//  regen = [미리보기 재생성]: 이미 있는 영상도 다시 만듦 (덮어씀)
	const LPCWSTR caption = regen ? L"미리보기 재생성" : L"미리보기 일괄 만들기";
	if (PreviewVideo::FindFfmpeg().IsEmpty())
	{
		::MessageBoxW(parent ? parent->GetSafeHwnd() : GetSafeHwnd(),
			L"ffmpeg.exe 를 찾을 수 없습니다.\n\nffmpeg.exe 를 프로그램(RuliTissue.exe) 폴더에 넣은 뒤 다시 시도하세요.\n"
			L"(프로그램 폴더\\ffmpeg\\bin\\ffmpeg.exe 또는 PATH 에 있어도 됩니다)", caption, MB_ICONINFORMATION);
		return;
	}
	CWaitCursor wait;
	std::vector<int> items;
	int has = 0;
	for (size_t i = 0; i < m_lib.items.size(); ++i)
	{
		const int idx = static_cast<int>(i);
		if (IsItemOffline(idx))
			continue;
		const CString& path = m_lib.items[idx].path;
		if (m_prevBusy && path.CompareNoCase(m_prevBusyPath) == 0)
			continue;
		bool queued = false;
		for (const PreviewJob& j : m_prevQueue)
			if (j.path.CompareNoCase(path) == 0) { queued = true; break; }
		if (queued)
			continue;
		if (::PathFileExistsW(PreviewFileOf(idx)))
		{
			++has;
			if (!regen)
				continue;   // 재생성이면 이미 있는 것도 다시
		}
		if (::PathFileExistsW(path))
			items.push_back(idx);
	}
	const HWND owner = parent ? parent->GetSafeHwnd() : GetSafeHwnd();
	if (items.empty())
	{
		CString t;
		if (regen)
			t = L"미리보기를 만들 영상이 없습니다.";
		else
			t.Format(L"미리보기를 새로 만들 영상이 없습니다.\n(이미 미리보기가 있는 영상 %d편)", has);
		::MessageBoxW(owner, t, caption, MB_ICONINFORMATION);
		return;
	}
	CString t;
	if (regen)
		t.Format(L"영상 %d편의 미리보기를 모두 다시 만듭니다.\n(이미 있는 미리보기 %d개는 새로 만든 것으로 바뀜)\n\n"
			L"백그라운드에서 한 편씩 만들고 진행은 아래 상태 줄에 표시됩니다.\n영상이 많으면 오래 걸릴 수 있습니다. 계속할까요?",
			static_cast<int>(items.size()), has);
	else
		t.Format(L"미리보기가 없는 영상 %d편의 미리보기를 만듭니다.\n(이미 있는 영상 %d편은 건너뜀)\n\n"
			L"백그라운드에서 한 편씩 만들고 진행은 아래 상태 줄에 표시됩니다.\n영상이 많으면 오래 걸릴 수 있습니다. 계속할까요?",
			static_cast<int>(items.size()), has);
	if (::MessageBoxW(owner, t, caption, MB_ICONQUESTION | MB_YESNO) != IDYES)
		return;
	QueuePreviews(items);
}

void CRuliTissueDlg::CleanOrphanPreviews(CWnd* parent)
{
	// 어느 영상에도 연결되지 않은 미리보기 파일 (0.92 이하에서 탐색기로 옮겨 끊긴 것 · DB 에서 지운 영상의 것) 삭제
	//  - 연결 안 된 이동식 디스크의 영상도 DB 에 있으므로 그 미리보기는 남김
	//  - 만드는 중 · 대기 중인 미리보기와 만들다 남은 임시 파일(*.part, 만드는 중이 아닐 때만)
	const HWND owner = parent ? parent->GetSafeHwnd() : GetSafeHwnd();
	const CString dir = PreviewVideo::GetPreviewDir();
	std::set<CString> keep;
	for (const VideoItem& v : m_lib.items)
		keep.insert(CString(m_lib.PreviewKeyOf(v)).MakeLower());
	for (const PreviewJob& j : m_prevQueue)
		keep.insert(CString(::PathFindFileNameW(j.out)).MakeLower());
	std::vector<CString> files;
	ULONGLONG bytes = 0;
	for (LPCWSTR pat : { L"\\*.mp4", L"\\*.part" })
	{
		const bool part = (wcscmp(pat, L"\\*.part") == 0);
		if (part && m_prevBusy)
			continue;   // 만드는 중이면 임시 파일은 그대로
		WIN32_FIND_DATAW fd = {};
		HANDLE h = ::FindFirstFileW(dir + pat, &fd);
		if (h == INVALID_HANDLE_VALUE)
			continue;
		do
		{
			if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
				continue;
			CString name = fd.cFileName;
			CString stem = name;
			const int dot = stem.ReverseFind(L'.');
			if (dot > 0)
				stem = stem.Left(dot);
			if (!part && (keep.count(CString(stem).MakeLower()) || keep.count(CString(name).MakeLower())))
				continue;   // 영상에 연결된 미리보기
			files.push_back(dir + L"\\" + name);
			bytes += (static_cast<ULONGLONG>(fd.nFileSizeHigh) << 32) | fd.nFileSizeLow;
		} while (::FindNextFileW(h, &fd));
		::FindClose(h);
	}
	if (files.empty())
	{
		::MessageBoxW(owner, L"끊긴 미리보기 파일이 없습니다. (모든 미리보기가 영상에 연결되어 있음)", L"끊긴 미리보기 정리", MB_ICONINFORMATION);
		return;
	}
	CString t;
	t.Format(L"어느 영상에도 연결되지 않은 미리보기 파일 %d개 (%.1f MB) 를 삭제합니다.\n"
		L"(예전 버전에서 영상을 탐색기로 옮겨 끊긴 것 · DB 에서 지운 영상의 것 - 다시 만들 수 있음)\n\n계속할까요?",
		static_cast<int>(files.size()), bytes / (1024.0 * 1024.0));
	if (::MessageBoxW(owner, t, L"끊긴 미리보기 정리", MB_ICONQUESTION | MB_YESNO | MB_DEFBUTTON2) != IDYES)
		return;
	CWaitCursor wait;
	StopPreviewPlayer();
	StopWallPlayers();   // 월 모드 칸이 파일을 열고 있을 수 있음
	int deleted = 0;
	for (const CString& f : files)
		if (::DeleteFileW(f))
			++deleted;
	m_previewExists.clear();
	CString done;
	done.Format(L"미리보기 파일 %d개를 삭제했습니다.%s", deleted, deleted < static_cast<int>(files.size()) ? L" (일부는 사용 중이라 지우지 못함)" : L"");
	::MessageBoxW(owner, done, L"끊긴 미리보기 정리", MB_ICONINFORMATION);
}

void CRuliTissueDlg::DeleteAllPreviews(CWnd* parent)
{
	const HWND owner = parent ? parent->GetSafeHwnd() : GetSafeHwnd();
	const CString dir = PreviewVideo::GetPreviewDir();
	// 미리보기 파일 (*.mp4) + 만들다 남은 임시 파일 (*.part)
	std::vector<CString> files;
	ULONGLONG bytes = 0;
	for (LPCWSTR pat : { L"\\*.mp4", L"\\*.part" })
	{
		WIN32_FIND_DATAW fd = {};
		HANDLE h = ::FindFirstFileW(dir + pat, &fd);
		if (h == INVALID_HANDLE_VALUE)
			continue;
		do
		{
			if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
				continue;
			files.push_back(dir + L"\\" + fd.cFileName);
			bytes += (static_cast<ULONGLONG>(fd.nFileSizeHigh) << 32) | fd.nFileSizeLow;
		} while (::FindNextFileW(h, &fd));
		::FindClose(h);
	}
	if (files.empty() && !m_prevBusy && m_prevQueue.empty())
	{
		::MessageBoxW(owner, L"지울 미리보기 파일이 없습니다.", L"미리보기 모두 삭제", MB_ICONINFORMATION);
		return;
	}
	CString t;
	t.Format(L"미리보기 파일 %d개 (%.1f MB) 를 모두 삭제합니다.\n영상 파일은 지우지 않습니다.", static_cast<int>(files.size()), bytes / (1024.0 * 1024.0));
	if (m_prevBusy || !m_prevQueue.empty())
		t += L"\n\n미리보기를 만드는 중입니다. 만들기를 멈추고 남은 대기열도 비웁니다.";
	t += L"\n\n계속할까요?";
	if (::MessageBoxW(owner, t, L"미리보기 모두 삭제", MB_ICONWARNING | MB_YESNO | MB_DEFBUTTON2) != IDYES)
		return;

	CWaitCursor wait;
	// 재생 · 만들기 멈춤 (파일 잠김 방지) - 만드는 중인 스레드는 ffmpeg 를 끝내고 돌아올 때까지 기다림
	StopPreviewPlayer();
	m_hoverItem = -1;
	m_prevQueue.clear();
	if (m_prevBusy)
	{
		m_prevCancel = true;
		if (m_prevThread.joinable())
			m_prevThread.join();
		// 남은 결과 메시지는 버리고 상태 정리
		MSG msg;
		while (::PeekMessageW(&msg, GetSafeHwnd(), WM_APP_PREVIEW_DONE, WM_APP_PREVIEW_DONE, PM_REMOVE))
			delete reinterpret_cast<PreviewVideo::Result*>(msg.lParam);
		m_prevBusy = false;
		m_prevBusyPath.Empty();
		m_prevDone = m_prevTotal = m_prevOk = 0;
		m_prevFirstError.Empty();
		m_prevStopped = false;
		SetGearSpin(false);
	}
	// 대기열이 비었어도 끝난 작업 스레드가 남아 있으면 정리
	if (m_prevThread.joinable())
		m_prevThread.join();

	int deleted = 0, failed = 0;
	for (const CString& f : files)
		(::DeleteFileW(f) ? deleted : failed)++;
	CString done;
	if (failed == 0)
		done.Format(L"미리보기 파일 %d개를 삭제했습니다.", deleted);
	else
		done.Format(L"미리보기 파일 %d개를 삭제했습니다. (%d개는 지우지 못함 - 사용 중일 수 있습니다)", deleted, failed);
	SetDlgItemText(IDC_STATIC_STATUS, done);
	::MessageBoxW(owner, done, L"미리보기 모두 삭제", failed ? MB_ICONWARNING : MB_ICONINFORMATION);
}

void CRuliTissueDlg::StopPreviews()
{
	// 미리보기 만들기 중단: 남은 대기열은 버리고, 지금 만드는 것은 ffmpeg 를 끝냄 (끝 알림 OnPreviewDone → StartNextPreview 에서 정리 · 톱니바퀴 멈춤)
	if (!m_prevBusy || m_prevStopped)
		return;
	m_prevQueue.clear();
	m_prevStopped = true;
	m_prevCancel = true;
	SetDlgItemText(IDC_STATIC_STATUS, L"미리보기 만들기를 멈추는 중...");
}

void CRuliTissueDlg::UpdatePreviewStatus()
{
	if (!m_prevBusy)
		return;
	CString t;
	t.Format(L"미리보기 만드는 중 (%d / %d): %s", m_prevDone + 1, m_prevTotal, ::PathFindFileNameW(m_prevBusyPath));
	SetDlgItemText(IDC_STATIC_STATUS, t);
	SetGearSpin(true);
	if (m_btnSettings.GetSafeHwnd())
	{
		CString tip;
		tip.Format(L"설정 - 미리보기 만드는 중 (%d / %d)", m_prevDone + 1, m_prevTotal);
		m_btnSettings.SetTooltip(tip);
	}
}

void CRuliTissueDlg::StartNextPreview()
{
	if (m_prevThread.joinable())
		m_prevThread.join();
	if (m_prevQueue.empty())
	{
		// 모두 끝남: 결과 한 줄 (실패가 있으면 첫 실패 이유를 한 번 알림)
		const bool any = (m_prevTotal > 0);
		CString t;
		if (m_prevStopped)
		{
			t.Format(L"미리보기 만들기를 중단했습니다. (%d편 만듦)", m_prevOk);
			SetDlgItemText(IDC_STATIC_STATUS, t);
		}
		else if (any)
		{
			if (m_prevOk == m_prevTotal)
				t.Format(L"미리보기 영상 %d편을 만들었습니다.", m_prevOk);
			else
				t.Format(L"미리보기 영상: %d편 만듦, %d편 실패", m_prevOk, m_prevTotal - m_prevOk);
			SetDlgItemText(IDC_STATIC_STATUS, t);
		}
		const CString err = m_prevFirstError;
		m_prevStopped = false;
		SetGearSpin(false);   // 톱니바퀴 멈춤
		m_prevBusy = false;
		m_prevBusyPath.Empty();
		m_prevDone = m_prevTotal = m_prevOk = 0;
		m_prevFirstError.Empty();
		if (!err.IsEmpty())
			AfxMessageBox(err, MB_ICONWARNING);
		return;
	}
	const PreviewJob job = m_prevQueue.front();
	m_prevQueue.pop_front();
	m_prevBusy = true;
	m_prevCancel = false;
	m_prevBusyPath = job.path;
	if (m_pPrevPlayer->IsPlaying() && m_pPrevPlayer->File().CompareNoCase(job.out) == 0)
		StopPreviewPlayer();   // 다시 만드는 영상의 미리보기가 재생 중이면 멈춤 (파일 잠김)
	UpdatePreviewStatus();
	const HWND hwnd = GetSafeHwnd();
	const CString ffmpeg = m_ffmpegPath;
	std::atomic<bool>* cancel = &m_prevCancel;   // 창이 닫힐 때 OnDestroy 가 스레드를 기다리므로 유효
	const PreviewVideo::Options opt = PreviewVideo::Options::FromSettings();   // 설정의 미리보기 품질 (UI 스레드에서 읽음)
	m_prevThread = std::thread([hwnd, ffmpeg, job, cancel, opt]()
	{
		const HRESULT co = ::CoInitializeEx(nullptr, COINIT_MULTITHREADED);   // 영상 길이 읽기 (속성 · Media Foundation)
		const CMediaInfoLabel::Info info = CMediaInfoLabel::ReadInfoCached(job.path);
		const double dur = info.duration100ns > 0 ? static_cast<double>(info.duration100ns) / 1e7 : 0.0;
		PreviewVideo::Result* r = new PreviewVideo::Result(PreviewVideo::Make(ffmpeg, job.path, job.out, dur, *cancel, opt));
		if (SUCCEEDED(co))
			::CoUninitialize();
		if (!::PostMessageW(hwnd, WM_APP_PREVIEW_DONE, 0, reinterpret_cast<LPARAM>(r)))
			delete r;
	});
}

LRESULT CRuliTissueDlg::OnPreviewDone(WPARAM, LPARAM lParam)
{
	std::unique_ptr<PreviewVideo::Result> r(reinterpret_cast<PreviewVideo::Result*>(lParam));
	if (m_prevThread.joinable())
		m_prevThread.join();
	m_previewExists.clear();   // [월 모드] 새로 만든 미리보기를 바로 보게
	if (r)
	{
		++m_prevDone;
		if (r->ok)
			++m_prevOk;
		else if (!r->canceled && m_prevFirstError.IsEmpty())
			m_prevFirstError = CString(::PathFindFileNameW(r->video)) + L"\n\n" + r->error;
	}
	StartNextPreview();   // 대기열의 다음 영상 (없으면 끝)
	return 0;
}

CString CRuliTissueDlg::ShotFolderName(const CString& code)
{
	// 스크린샷 폴더 이름: "품번_Screenshot" (한 폴더에 영상이 여러 개여도 영상마다 따로) - 품번이 없으면 예전처럼 "Screenshot"
	CString c = code;
	c.Trim();
	for (int i = 0; i < c.GetLength(); ++i)
		if (wcschr(L"\\/:*?\"<>|", c[i]))
			c.SetAt(i, L'_');   // 폴더 이름에 쓸 수 없는 글자
	c.TrimRight(L". ");
	return c.IsEmpty() ? CString(L"Screenshot") : c + L"_Screenshot";
}

void CRuliTissueDlg::RefreshShotStrip()
{
	// 영상 스크린샷: <영상 폴더>\<품번>_Screenshot\ 의 이미지 (없으면 예전 <영상 폴더>\Screenshot\)
	//  - 파일 이름이 영상 이름으로 시작하는 것이 있으면 그것만, 없으면 폴더 전체
	if (!m_shotStrip.GetSafeHwnd())
		return;
	std::vector<CString> list;
	if (ShotStripShown() && m_curItem >= 0 && m_curItem < static_cast<int>(m_lib.items.size()) && !IsItemOffline(m_curItem))
	{
		const VideoItem& v = m_lib.items[m_curItem];
		CString dir = v.path;
		::PathRemoveFileSpecW(dir.GetBuffer());
		dir.ReleaseBuffer();
		dir += L"\\";
		const CString named = dir + ShotFolderName(v.code);
		dir = ::PathIsDirectoryW(named) ? named + L"\\" : dir + L"Screenshot\\";   // 새 폴더가 없으면 예전 Screenshot 폴더
		CString stem = v.FileName();
		::PathRemoveExtensionW(stem.GetBuffer());
		stem.ReleaseBuffer();
		std::vector<CString> all, mine;
		WIN32_FIND_DATAW fd = {};
		HANDLE h = ::FindFirstFileW(dir + L"*", &fd);
		if (h != INVALID_HANDLE_VALUE)
		{
			do
			{
				if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
					continue;
				CString ext = ::PathFindExtensionW(fd.cFileName);
				ext.MakeLower();
				if (ext != L".jpg" && ext != L".jpeg" && ext != L".png" && ext != L".webp" && ext != L".bmp" && ext != L".gif")
					continue;
				const CString full = dir + fd.cFileName;
				all.push_back(full);
				if (!stem.IsEmpty() && _wcsnicmp(fd.cFileName, stem, stem.GetLength()) == 0)
					mine.push_back(full);
			} while (::FindNextFileW(h, &fd));
			::FindClose(h);
		}
		list.swap(mine.empty() ? all : mine);
		std::sort(list.begin(), list.end(), [](const CString& a, const CString& b) { return ::StrCmpLogicalW(a, b) < 0; });
	}
	// 다른 영상을 고르면 스크롤을 맨 위로 (파일 수가 같아도)
	const CString video = (m_curItem >= 0 && m_curItem < static_cast<int>(m_lib.items.size())) ? m_lib.items[m_curItem].path : CString();
	if (video.CompareNoCase(m_shotVideo) != 0)
	{
		m_shotVideo = video;
		m_shotStrip.ScrollToStart();
	}
	if (list != m_shotFiles)
	{
		m_shotFiles.swap(list);
		m_shotStrip.SetCount(static_cast<int>(m_shotFiles.size()));   // 맨 위로
		if (m_shotThumbs.size() > 300)
			m_shotThumbs.clear();
	}
	m_shotStrip.Invalidate(FALSE);
}
