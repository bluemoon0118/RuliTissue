#include "pch.h"
#include "RuliTissueDlgShared.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// 메인 창 - 영상 상세 칸: 보이기 · 저장(전체 저장 / 별점 · 검열 · 물방울 빠른 저장), 제작사 · 레이블 · 태그 고르기 · 입력, 품번 복사, 자동 완성 목록
//  (CRuliTissueDlg 를 주제별 .cpp 로 나눈 것 - 선언은 RuliTissueDlg.h)

void CRuliTissueDlg::SetupSuggestions()
{
	// 입력 칸을 직접 입력할 수 있게 (예전에는 [선택...] 전용 읽기 전용)
	CSuggestEdit* edits[] = { &m_editActors, &m_editVAliases, &m_editStudio, &m_editTags };
	for (CSuggestEdit* e : edits)
	{
		e->SetReadOnly(FALSE);
		e->SetColors(kEditColor, kTextColor, kButtonColor, TCOL(TC_HINT));
	}

	// 배우: 이름 + 별칭 (별칭을 고르면 저장할 때 배우 이름 + 참여 별칭으로 정리됨)
	m_editActors.Setup([this](std::vector<SuggestItem>& out)
	{
		for (const ActorInfo& a : m_lib.actors)
		{
			out.push_back({ a.name, a.name });
			for (const CString& al : CVideoLibrary::SplitList(a.aliases))
				out.push_back({ al + L"\t" + a.name + L"의 별칭", al });
		}
	}, true);

	// 별칭: 이 영상 배우의 별칭을 먼저, 그다음 다른 배우의 별칭
	m_editVAliases.Setup([this](std::vector<SuggestItem>& out)
	{
		CString actorsText;
		m_editActors.GetWindowText(actorsText);
		std::set<int> inVideo;
		for (const CString& n : CVideoLibrary::SplitList(actorsText))
		{
			const int idx = m_lib.FindActorByAnyName(n);
			if (idx >= 0)
				inVideo.insert(idx);
		}
		for (int pass = 0; pass < 2; ++pass)
		{
			for (size_t i = 0; i < m_lib.actors.size(); ++i)
			{
				if ((inVideo.count(static_cast<int>(i)) != 0) != (pass == 0))
					continue;
				const ActorInfo& a = m_lib.actors[i];
				for (const CString& al : CVideoLibrary::SplitList(a.aliases))
					out.push_back({ al + L"\t" + a.name, al });
			}
		}
	}, true);
	// 다른 배우의 별칭을 고르면 그 배우를 배우 칸에도 추가 (저장 시 별칭이 정리되지 않도록)
	m_editVAliases.m_onAccept = [this](const SuggestItem& item)
	{
		const int idx = m_lib.FindActorByAnyName(item.value);
		if (idx < 0)
			return;
		CString actorsText;
		m_editActors.GetWindowText(actorsText);
		std::vector<CString> list = CVideoLibrary::SplitList(actorsText);
		for (const CString& n : list)
		{
			if (m_lib.FindActorByAnyName(n) == idx)
				return;   // 이미 있음
		}
		list.push_back(m_lib.actors[idx].name);
		m_editActors.SetWindowText(CVideoLibrary::JoinList(list));
	};

	// 스튜디오 (하나)
	m_editStudio.Setup([this](std::vector<SuggestItem>& out)
	{
		for (const NamedInfo& n : m_lib.studios)
			out.push_back({ n.name, n.name });
	}, false);

	// 태그 (여러 개)
	m_editTags.Setup([this](std::vector<SuggestItem>& out)
	{
		for (const NamedInfo& n : m_lib.tagInfos)
			out.push_back({ n.name, n.name });
	}, true);
}

void CRuliTissueDlg::HideSuggestions()
{
	m_editActors.HidePopup();
	m_editVAliases.HidePopup();
	m_editStudio.HidePopup();
	m_editTags.HidePopup();
	m_tagChips.m_edit.HidePopup();
	m_actorChips.m_edit.HidePopup();
	if (m_studioChips.GetSafeHwnd())
		m_studioChips.m_edit.HidePopup();
	if (m_labelChips.GetSafeHwnd())
		m_labelChips.m_edit.HidePopup();
	if (m_seriesChips.GetSafeHwnd())
		m_seriesChips.m_edit.HidePopup();
}

void CRuliTissueDlg::ShowDetails(int idx)
{
	SetNameRich(false);   // 스튜디오 상세의 직접 그리기 해제 (일반 글자로)
	m_pendingImage.Empty();   // 다른 영상으로 바뀌면 저장 안 한 새 이미지는 버림 (CommitDetails 가 먼저 저장함)
	m_loadingDetails = true;
	m_curItem = (idx >= 0 && idx < static_cast<int>(m_lib.items.size())) ? idx : -1;

	const bool offline = IsItemOffline(m_curItem);   // 연결 안 된 이동식 디스크 영상 → 보기만
	const BOOL enable = (m_curItem >= 0 && !offline);
	if (m_curItem >= 0)
	{
		const VideoItem& v = m_lib.items[m_curItem];
		m_staticName.SetWindowText(v.FileName());
		if (m_mediaInfo.GetSafeHwnd())
		{
			const int before = m_mediaInfo.NeededWidth();
			// fps / 해상도 (연결 안 된 이동식 디스크는 읽지 않음): 캐시에 있으면 바로, 없으면 백그라운드 읽기(CardMediaInfo) → OnCardMediaReady 가 채움
			//  (예전에는 화면 스레드에서 영상 파일을 직접 열어서, 잠든 디스크 · 문제 있는 파일이면 탭을 옮길 때 격자도 안 그려진 채 먹통)
			if (offline)
				m_mediaInfo.SetFile(CString());
			else if (!m_mediaInfo.SetFileCachedOnly(v.path))
			{
				if (const CMediaInfoLabel::Info* mi = CardMediaInfo(v.path))
					m_mediaInfo.SetInfo(v.path, *mi);
			}
			if (m_layoutReady && m_mediaInfo.NeededWidth() != before)
			{
				CRect client;
				GetClientRect(&client);
				LayoutControls(client.Width(), client.Height());   // 칸 폭이 바뀌면 파일 이름 칸도 다시 맞춤
			}
		}
		m_starRating.SetRating(v.rating);
		m_comboCensor.SetCurSel(CVideoLibrary::CensorOrderOf(v.censor));   // 콤보 = 보이는 순서
		m_dropCounter.SetCount(v.oCount);
		RelayoutDropCounter();
		UpdatePlayInfo();
		m_editCode.SetWindowText(v.code);
		m_editTitle.SetWindowText(v.title);
		SYSTEMTIME st = {};
		if (ParseDate(v.release, st))
			m_dateRelease.SetTime(&st);
		else
			m_dateRelease.SetTime(static_cast<LPSYSTEMTIME>(nullptr));   // 없음 (체크 해제)
		m_editActors.SetWindowText(v.actors);
		m_editVAliases.SetWindowText(v.actorAliases);
		m_editStudio.SetWindowText(v.studio);
		if (m_labelChips.GetSafeHwnd())
		{
			std::vector<CString> lt;
			if (!v.label.IsEmpty()) lt.push_back(v.label);
			m_labelChips.SetTags(lt);
		}
		if (m_seriesChips.GetSafeHwnd())
		{
			std::vector<CString> st;
			if (!v.series.IsEmpty()) st.push_back(v.series);
			m_seriesChips.SetTags(st);
		}
		m_editSeries.SetWindowText(v.seriesTitle);
		m_editTags.SetWindowText(v.tags);
	}
	else
	{
		m_staticName.SetWindowText(L"(선택된 동영상 없음)");
		if (m_mediaInfo.GetSafeHwnd() && m_mediaInfo.NeededWidth() > 0)
		{
			m_mediaInfo.SetFile(CString());
			if (m_layoutReady)
			{
				CRect client;
				GetClientRect(&client);
				LayoutControls(client.Width(), client.Height());
			}
		}
		m_starRating.SetRating(0);
		m_comboCensor.SetCurSel(0);
		m_dropCounter.SetCount(0);
		if (m_playInfo.GetSafeHwnd()) m_playInfo.Invalidate(FALSE);
		m_editCode.SetWindowText(L"");
		m_editTitle.SetWindowText(L"");
		m_dateRelease.SetTime(static_cast<LPSYSTEMTIME>(nullptr));
		m_editActors.SetWindowText(L"");
		m_editVAliases.SetWindowText(L"");
		m_editStudio.SetWindowText(L"");
		if (m_labelChips.GetSafeHwnd())
			m_labelChips.SetTags({});
		if (m_seriesChips.GetSafeHwnd())
			m_seriesChips.SetTags({});
		m_editSeries.SetWindowText(L"");
		m_editTags.SetWindowText(L"");
	}
	UpdatePreview(m_curItem);
	RefreshShotStrip();   // 설정이 영상 스크린샷이면 태그 아래 격자

	m_starRating.EnableWindow(enable);
	m_dropCounter.EnableWindow(enable);
	m_editCode.EnableWindow(enable);
	m_editTitle.EnableWindow(enable);
	GetDlgItem(IDC_BTN_CHANGEIMAGE)->EnableWindow(enable);
	GetDlgItem(IDC_BTN_SEARCHIMAGE)->EnableWindow(enable);
	m_dateRelease.EnableWindow(enable);
	m_comboCensor.EnableWindow(enable);
	m_editActors.EnableWindow(enable);
	GetDlgItem(IDC_BTN_PICKACTORS)->EnableWindow(enable);
	m_editVAliases.EnableWindow(enable);
	GetDlgItem(IDC_BTN_PICKVALIASES)->EnableWindow(enable);
	m_editStudio.EnableWindow(enable);
	GetDlgItem(IDC_BTN_PICKSTUDIO)->EnableWindow(enable);
	m_studioChips.EnableWindow(enable);
	if (m_labelChips.GetSafeHwnd())
		m_labelChips.EnableWindow(enable);
	if (m_seriesChips.GetSafeHwnd())
		m_seriesChips.EnableWindow(enable);
	m_editSeries.EnableWindow(enable);
	GetDlgItem(IDC_BTN_PICKTAGS)->EnableWindow(enable);
	m_editTags.EnableWindow(enable);
	m_tagChips.EnableWindow(enable);
	m_actorChips.EnableWindow(enable);

	m_detailsDirty = false;
	// 임시 항목은 바꾼 내용이 없어도 [저장]으로 정식 DB에 등록할 수 있음
	const bool pending = (m_curItem >= 0 && m_lib.items[m_curItem].pending && !offline);
	GetDlgItem(IDC_BTN_SAVE)->EnableWindow(pending ? TRUE : FALSE);
	if (pending)
		m_staticName.SetWindowText(m_lib.items[m_curItem].FileName() + L"   [임시 - 저장하면 DB 등록]");
	else if (offline)
		m_staticName.SetWindowText(m_lib.items[m_curItem].FileName() + L"   [이동식 디스크 연결 안 됨 - 수정 불가]");
	m_loadingDetails = false;
	RelayoutIfLabelRowChanged();   // 레이블 유무에 따라 [제작사] / [레이블] 줄
}

void CRuliTissueDlg::RelayoutIfLabelRowChanged(bool focusRow)
{
	if (m_studioCard.GetSafeHwnd())
	{
		// 카드 모양: 줄 전환 없이 카드 · 라벨 글자만 갱신
		{ m_studioCard.Invalidate(FALSE); if (m_labelCard.GetSafeHwnd()) m_labelCard.Invalidate(FALSE); }
		const bool shown = LabelRowShown();
		if (shown != m_labelRowShown)
		{
			m_labelRowShown = shown;
			SetDlgItemText(IDC_STATIC_STUDIO_LBL, shown ? L"레이블" : L"제작사");
		}
		return;
	}
	if (!m_layoutReady || LabelRowShown() == m_labelRowShown)
		return;
	CRect client;
	GetClientRect(&client);
	LayoutControls(client.Width(), client.Height());
	if (!focusRow)
		return;
	if (LabelRowShown())
		m_labelChips.m_edit.SetFocus();      // 바뀐 줄에서 계속 입력
	else if (m_studioChips.GetSafeHwnd())
		m_studioChips.m_edit.SetFocus();
}

void CRuliTissueDlg::UpdateCodeSeriesText()
{
	if (!m_staticCodeSeries.GetSafeHwnd())
		return;
	CString code, label, desc;
	if (m_curItem >= 0)
		m_editCode.GetWindowText(code);
	SeriesInfo s;
	CString studio;
	if (m_curItem >= 0)
		m_editStudio.GetWindowText(studio);
	if (!code.IsEmpty() && m_lib.SeriesInfoForCode(code, s, studio))
	{
		label = s.label;   // 시리즈의 라벨명
		desc = s.desc;     // 설명 (회색)
	}
	if (label != m_codeSeriesLabel || desc != m_codeSeriesDesc)
	{
		m_codeSeriesLabel = label;
		m_codeSeriesDesc = desc;
		m_staticCodeSeries.Invalidate(FALSE);
	}
}

void CRuliTissueDlg::OnDetailsChanged()
{
	UpdateCodeSeriesText();   // 품번을 고치면 라벨명도 바로
	if (m_studioCard.GetSafeHwnd())
	{
		{ m_studioCard.Invalidate(FALSE); if (m_labelCard.GetSafeHwnd()) m_labelCard.Invalidate(FALSE); }   // 제작사 / 레이블 카드
		CString st;
		m_editStudio.GetWindowText(st);
		st.Trim();
		CString want = (LabelRowShown() && st.IsEmpty()) ? L"레이블" : L"제작사";   // 제작사 + 레이블이면 "제작사" (카드에 둘 다)
		CString cur;
		GetDlgItemText(IDC_STATIC_STUDIO_LBL, cur);
		if (cur != want)
			SetDlgItemText(IDC_STATIC_STUDIO_LBL, want);
	}
	if (m_loadingDetails || m_curItem < 0 || IsItemOffline(m_curItem))
		return;
	m_detailsDirty = true;
	GetDlgItem(IDC_BTN_SAVE)->EnableWindow(TRUE);
}

void CRuliTissueDlg::OnDtnReleaseChanged(NMHDR* /*pNMHDR*/, LRESULT* pResult)
{
	if (m_actorStrip.GetSafeHwnd())
		m_actorStrip.Invalidate(FALSE);   // 배우 카드의 제작 당시 나이 다시 계산
	OnDetailsChanged();
	*pResult = 0;
}

void CRuliTissueDlg::FillCensorCombo()
{
	if (!m_comboCensor.GetSafeHwnd())
		return;
	const int sel = m_comboCensor.GetCurSel();
	m_comboCensor.ResetContent();
	std::vector<COLORREF> colors;
	for (int i = 0; i < CVideoLibrary::kCensorCount; ++i)
	{
		const int value = CVideoLibrary::CensorValueAt(i);             // 보이는 순서 (LTX 는 모자이크파괴와 무수정 사이)
		m_comboCensor.AddString(CVideoLibrary::CensorName(value, 0));   // 영상 상세 콤보는 항상 한글
		colors.push_back(CensorColor(value));                           // 글자색: 영상 카드의 검열 색과 같음
	}
	m_comboCensor.SetItemColors(colors);
	m_comboCensor.SetCurSel(sel >= 0 ? sel : 0);
}

void CRuliTissueDlg::OnCbnSelchangeCensor()
{
	if (m_curItem < 0)
		return;
	QuickCommitRatingCensor();   // 바로 반영 (별점과 같이), 디스크 저장은 1초 뒤 한 번
}

void CRuliTissueDlg::QuickCommitRatingCensor()
{
	if (m_loadingDetails || m_curItem < 0 || m_curItem >= static_cast<int>(m_lib.items.size()) || IsItemOffline(m_curItem))
		return;
	VideoItem& v = m_lib.items[m_curItem];
	if (m_detailsDirty || v.pending)
	{
		// 다른 칸을 고치던 중 / 임시 항목(저장하면 정식 등록): 예전처럼 전체 저장
		OnDetailsChanged();
		CommitDetails();
		return;
	}
	v.rating = m_starRating.GetRating();
	v.censor = CVideoLibrary::CensorValueAt((std::max)(0, m_comboCensor.GetCurSel()));   // 콤보 순서 → 저장 값
	v.oCount = m_dropCounter.GetCount();   // 물방울 카운트
	m_lib.SyncPartGroup(static_cast<size_t>(m_curItem));   // 분할 파일: 같은 묶음도 같은 값
	m_list.Invalidate(FALSE);
	m_grid.Invalidate(FALSE);   // 카드의 별점 리본 · 검열 표시
	ScheduleSave();
}

void CRuliTissueDlg::ScheduleSave()
{
	m_saveDeferred = true;
	SetTimer(kDeferSaveTimer, 1000, nullptr);   // 다시 부르면 1초부터 다시 셈
}

void CRuliTissueDlg::FlushDeferredSave()
{
	if (!m_saveDeferred)
		return;
	m_saveDeferred = false;
	if (GetSafeHwnd())
		KillTimer(kDeferSaveTimer);
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
}

void CRuliTissueDlg::CommitDetails()
{
	CommitNamedMemo();   // 제작사 탭 메모 칸도 함께 저장
	if (!m_detailsDirty || m_curItem < 0 || m_curItem >= static_cast<int>(m_lib.items.size()))
	{
		FlushDeferredSave();   // 다른 영상으로 넘어가기 · 창 닫기 등: 미뤄 둔 별점 저장을 지금
		return;
	}
	if (IsItemOffline(m_curItem))
	{
		m_detailsDirty = false;   // 연결 안 된 이동식 디스크 영상은 저장하지 않음
		m_pendingImage.Empty();
		FlushDeferredSave();
		return;
	}

	VideoItem& v = m_lib.items[m_curItem];
	v.rating = m_starRating.GetRating();
	v.censor = CVideoLibrary::CensorValueAt((std::max)(0, m_comboCensor.GetCurSel()));   // 콤보 순서 → 저장 값
	v.oCount = m_dropCounter.GetCount();

	m_editCode.GetWindowText(v.code);
	v.code.Trim();
	m_editTitle.GetWindowText(v.title);
	v.title.Replace(L"\r\n", L" ");   // 붙여 넣은 줄바꿈은 공백으로 (제목은 한 줄 값, 칸에서만 줄바꿈 표시)
	v.title.Replace(L'\r', L' ');
	v.title.Replace(L'\n', L' ');
	v.title.Trim();

	SYSTEMTIME st = {};
	if (m_dateRelease.GetTime(&st) == GDT_VALID)
		v.release.Format(L"%04d-%02d-%02d", st.wYear, st.wMonth, st.wDay);
	else
		v.release.Empty();

	CString actors;
	m_editActors.GetWindowText(actors);
	v.actors = NormalizeTags(actors);
	CString valiases;
	m_editVAliases.GetWindowText(valiases);
	v.actorAliases = NormalizeTags(valiases);
	m_lib.NormalizeVideoActors(v);   // 별칭으로 고른 배우 → 배우 이름 + 참여 별칭, 빠진 배우의 별칭 정리

	m_editStudio.GetWindowText(v.studio);
	v.studio.Trim();
	// 레이블: 영상에 저장하지 않음 (품번 DB 의 레이블 - 품번을 바꾸면 다시 찾음)
	v.label = m_lib.LabelForCode(v.code, v.studio);
	if (m_seriesChips.GetSafeHwnd())
	{
		v.series = m_seriesChips.Tags().empty() ? CString() : m_seriesChips.Tags()[0];
		v.series.Trim();
	}
	m_editSeries.GetWindowText(v.seriesTitle);   // 시리즈 이름 (자유 글자)
	v.seriesTitle.Trim();

	CString tags;
	m_editTags.GetWindowText(tags);
	v.tags = NormalizeTags(tags);
	{
		// 태그의 다른 이름으로 적은 것은 태그 이름으로 (중복은 하나로)
		std::vector<CString> out;
		for (const CString& t : CVideoLibrary::SplitList(v.tags))
		{
			const int n = m_lib.FindNamed(LIST_TAG, t);
			const CString name = (n >= 0) ? m_lib.tagInfos[n].name : t;
			if (std::find_if(out.begin(), out.end(), [&](const CString& o) { return o.CompareNoCase(name) == 0; }) == out.end())
				out.push_back(name);
		}
		v.tags = CVideoLibrary::JoinList(out);
	}


	// 새로 고른 이미지: 영상 파일 옆에 "영상이름.확장자" 로 저장
	if (!m_pendingImage.IsEmpty())
	{
		const CString src = m_pendingImage;
		m_pendingImage.Empty();
		// 분할 파일은 순번을 뗀 이름(ABC-123.jpg)으로 저장 → '_' 왼쪽 일치로 묶음 전체가 같은 이미지 사용
		bool ok = ApplyVideoImage(CVideoLibrary::PartGroupPath(v.path), src);
		if (ok)
		{
			const std::vector<size_t> sibs = m_lib.PartSiblings(static_cast<size_t>(m_curItem));
			if (!sibs.empty() || CVideoLibrary::PartGroupPath(v.path) != v.path)
			{
				// 파일별 이미지(ABC-123_2.jpg 등)가 남아 있으면 그쪽이 먼저 보이므로 휴지통으로
				std::vector<CString> paths;
				paths.push_back(v.path);
				for (size_t si : sibs)
					paths.push_back(m_lib.items[si].path);
				RecyclePartImages(paths, CVideoLibrary::PartGroupPath(v.path));
			}
		}
		if (ok)
		{
			ResetThumbnails();      // 카드 / 목록 이미지 다시 읽기
			UpdatePreview(m_curItem);
		}
		else
			AfxMessageBox(L"이미지를 영상 폴더에 저장하지 못했습니다.", MB_ICONWARNING);
	}

	// 영상 정보를 저장하면 임시 목록에서 정식 DB로 옮김
	const bool registered = v.pending;
	v.pending = false;
	// 분할 파일: 같은 묶음의 다른 파일도 같은 정보로 (임시 파일도 함께 등록)
	if (m_lib.SyncPartGroup(static_cast<size_t>(m_curItem)) > 0)
		UpdateStatus();

	m_detailsDirty = false;
	GetDlgItem(IDC_BTN_SAVE)->EnableWindow(FALSE);
	if (registered)
	{
		m_staticName.SetWindowText(v.FileName());
		UpdateStatus();
	}

	m_loadingDetails = true;
	m_editActors.SetWindowText(v.actors);
	m_editVAliases.SetWindowText(v.actorAliases);
	m_editStudio.SetWindowText(v.studio);
	m_editTags.SetWindowText(v.tags);
	m_loadingDetails = false;

	// 직접 입력한 새 배우/스튜디오/태그는 각 목록에도 추가 (레이블은 그 스튜디오의 레이블 목록에)
	m_lib.SyncActorsFromVideos();
	m_lib.SyncNamedFromVideos();
	m_loadingDetails = true;
	m_editStudio.SetWindowText(v.studio);   // 레이블 이름으로 적은 스튜디오 → 상위 스튜디오로 바뀌었을 수 있음
	if (m_labelChips.GetSafeHwnd())
	{
		std::vector<CString> lt;
		if (!v.label.IsEmpty()) lt.push_back(v.label);
		m_labelChips.SetTags(lt);
	}
	if (m_seriesChips.GetSafeHwnd())
	{
		std::vector<CString> st;
		if (!v.series.IsEmpty()) st.push_back(v.series);
		m_seriesChips.SetTags(st);
	}
	m_loadingDetails = false;
	RelayoutIfLabelRowChanged();   // 저장 때 레이블이 정리되면 줄 전환

	m_saveDeferred = false;   // 미뤄 둔 저장도 여기서 함께
	KillTimer(kDeferSaveTimer);
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
	m_list.Invalidate(FALSE);
	m_grid.Invalidate(FALSE);
	MarkCategoriesDirty();   // 배우/스튜디오/태그 개수 갱신
	// 배우 출연작 [연도별]: 참여 별칭(이름별 배경색) · 발매일(칸 위치)이 바뀌었을 수 있으므로 다시 만듦 (스크롤은 유지)
	if (YearViewActive())
		RebuildYearView();
}

void CRuliTissueDlg::OnBnClickedSave()
{
	// 임시 항목은 바꾼 내용이 없어도 저장 → 정식 DB 등록
	if (m_curItem >= 0 && m_curItem < static_cast<int>(m_lib.items.size()) && m_lib.items[m_curItem].pending)
		m_detailsDirty = true;
	CommitDetails();
}

void CRuliTissueDlg::ShowLabelGroupMenu(int firstCard, CPoint screen)
{
	// [레이블] 묶음 머리줄(레이블명) 오른쪽 클릭: 품번 DB 에 있는 묶음 = 그 항목을 골라 품번 관리 열기, 없는 묶음 = 새 품번으로 미리 채워 열기
	const int row = GridRowOf(firstCard);
	if (row < 0 || row >= static_cast<int>(m_view.size()))
		return;
	const int itemIdx = m_view[row];
	const CString code = LabelViewCode(itemIdx);
	int owner = -1, index = -1, part = -1;
	const bool reg = !code.IsEmpty() && m_lib.SeriesSlotForCode(code, owner, index, part, nullptr, m_lib.items[itemIdx].studio);
	CString seriesName;
	if (reg)
	{
		const std::vector<SeriesInfo> list = CVideoLibrary::ParseSeries(owner >= 0 && owner < static_cast<int>(m_lib.studios.size()) ? m_lib.studios[owner].series : m_lib.looseSeries);
		if (index >= 0 && index < static_cast<int>(list.size()))
			seriesName = list[index].name;
	}
	CString prefix = CVideoLibrary::CodePrefixOf(code);
	CMenu menu;
	menu.CreatePopupMenu();
	if (reg && !seriesName.IsEmpty())
		menu.AppendMenu(MF_STRING, 1, L"품번 관리에서 보기...");
	else
		menu.AppendMenu(MF_STRING | (prefix.IsEmpty() ? MF_GRAYED : 0), 2, L"품번 관리에 등록...");
	menu.AppendMenu(MF_SEPARATOR);
	menu.AppendMenu(MF_STRING, 3, L"품번 관리...");
	menu.SetDefaultItem(reg && !seriesName.IsEmpty() ? 1 : 2);
	const UINT cmd = DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD, screen.x, screen.y, this);
	if (cmd == 0)
		return;
	CString studio;
	if (owner >= 0 && owner < static_cast<int>(m_lib.studios.size()))
		studio = m_lib.studios[owner].name;
	else if (!reg)
		studio = m_lib.items[itemIdx].studio;
	CSeriesDlg dlg(m_lib, studio, this);
	if (cmd == 1)
	{
		dlg.m_selectOwner = (owner >= 0 && owner < static_cast<int>(m_lib.studios.size())) ? owner : -1;   // -1 = 제작사 없는 항목 (SeriesSlotForCode 는 studios.size())
		dlg.m_selectCode = seriesName;
	}
	else if (cmd == 2)
	{
		CString label;
		auto it = m_labelGroups.find(firstCard);
		if (it != m_labelGroups.end())
			label = !it->second.seriesLabel.IsEmpty() ? it->second.seriesLabel : it->second.label;
		dlg.m_newPrefill = true;
		dlg.m_newCode = prefix;
		dlg.m_newLabel = label;
		dlg.m_newStudio = m_lib.items[itemIdx].studio;
	}
	else if (cmd == 3 && m_mode == MODE_STUDIO && !m_drill.IsEmpty() && (m_catKind == CAT_VALUE || m_catKind == CAT_LABEL))
	{
		CSeriesDlg d2(m_lib, m_catValue, this);   // 지금 보고 있는 제작사
		OpenSeriesManager(d2);
		return;
	}
	OpenSeriesManager(dlg);
}

void CRuliTissueDlg::PickNamed(int kind)
{
	if (m_curItem < 0 || IsItemOffline(m_curItem))
		return;

	CEdit& edit = (kind == LIST_STUDIO) ? m_editStudio : m_editTags;
	CString current;
	edit.GetWindowText(current);
	current.Trim();
	CString curPub;   // 지금 붙은 공용 레이블 (상위 제작사가 없는 레이블 - 제작사와 함께 선택된 상태로 엶)
	if (kind == LIST_STUDIO && LabelRowShown())
	{
		const CString lb = m_labelChips.Tags()[0];
		const int li = m_lib.FindLabel(lb);
		if (li >= 0 && m_lib.FindNamed(LIST_STUDIO, m_lib.labelInfos[li].parent) < 0)
			curPub = m_lib.labelInfos[li].name;   // 공용 레이블: 제작사는 그대로 선택, 레이블은 따로
		else if (li >= 0)
			current = lb;   // 제작사 소속 레이블이면 레이블이 선택된 상태로 (등록 안 된 레이블은 제작사로 잘못 추가되므로 제작사로)
	}

	CNamePickDlg dlg(m_lib, kind, current, this);
	dlg.m_curLabel = curPub;
	const bool ok = (dlg.DoModal() == IDOK);
	if (ok && kind == LIST_STUDIO && (dlg.m_result != current || dlg.m_resultLabel.CompareNoCase(curPub) != 0) && m_studioChips.GetSafeHwnd())
	{
		// 제작사 칩에 넣은 것과 같게 처리: 레이블이면 레이블 + 상위 제작사, 제작사면 다른 제작사 레이블은 비움
		std::vector<CString> tags;
		if (!dlg.m_result.IsEmpty())
			tags.push_back(dlg.m_result);
		else if (!dlg.m_resultLabel.IsEmpty())
			tags.push_back(dlg.m_resultLabel);   // 공용 레이블만 → 제작사 없이 레이블
		else if (m_labelChips.GetSafeHwnd())
			m_labelChips.SetTags({});   // 선택 해제 = 제작사 · 레이블 모두 비움
		m_studioChips.SetTags(tags);
		if (m_studioChips.m_onChanged)
			m_studioChips.m_onChanged();
		if (m_labelChips.GetSafeHwnd() && !dlg.m_result.IsEmpty())
		{
			if (!dlg.m_resultLabel.IsEmpty() && m_lib.FindNamed(LIST_STUDIO, dlg.m_result) >= 0)
				m_labelChips.SetTags({ dlg.m_resultLabel });   // 제작사 + 공용 레이블
			else if (dlg.m_resultLabel.IsEmpty() && !curPub.IsEmpty() && !m_labelChips.Tags().empty() &&
			         m_labelChips.Tags()[0].CompareNoCase(curPub) == 0)
				m_labelChips.SetTags({});   // 공용 레이블 체크를 풀었음
		}
		OnDetailsChanged();
		CommitDetails();
		RelayoutIfLabelRowChanged();
	}
	else if (ok && dlg.m_result != current)
	{
		edit.SetWindowText(dlg.m_result);
		OnDetailsChanged();
		CommitDetails();   // 저장 + 분류 갱신
	}
	else if (dlg.m_added)   // 취소했어도 새로 만든 항목은 유지
	{
		m_lib.Save();
		MarkCategoriesDirty();
	}
}

void CRuliTissueDlg::OnStnClickedRatingLabel()
{
	// [별점] 라벨을 클릭하면 별점 0점(없음)으로 리셋 + 바로 저장
	if (m_curItem < 0 || !m_starRating.IsWindowEnabled() || m_starRating.GetRating() == 0)
		return;
	m_starRating.SetRating(0);
	OnDetailsChanged();
	CommitDetails();
	m_grid.Invalidate(FALSE);   // 카드의 별점 리본
}

void CRuliTissueDlg::OnBnClickedPickStudio()
{
	PickNamed(LIST_STUDIO);
}

void CRuliTissueDlg::OnEnChangeStudio()
{
	// 숨긴 스튜디오 칸이 바뀌면 (영상 선택, [선택...] 결과, 저장 후 정리) 칩도 갱신
	if (!m_syncingStudio && m_studioChips.GetSafeHwnd())
	{
		CString text;
		m_editStudio.GetWindowText(text);
		text.Trim();
		std::vector<CString> tags;
		if (!text.IsEmpty())
			tags.push_back(text);
		m_studioChips.SetTags(tags);
	}
	OnDetailsChanged();
}

void CRuliTissueDlg::SortTagsKo(std::vector<CString>& tags)
{
	// 가나다 순 (한글 → 자모 순, 영문 · 숫자는 Windows 정렬 규칙 - 숫자는 크기 순)
	std::stable_sort(tags.begin(), tags.end(), [](const CString& a, const CString& b)
	{
		return ::StrCmpLogicalW(a, b) < 0;
	});
}

void CRuliTissueDlg::OnEnChangeTags()
{
	// 숨긴 태그 칸이 바뀌면 (영상 선택, [선택...] 결과, 저장 후 정리) 칩도 갱신
	if (!m_syncingTags)
	{
		CString text;
		m_editTags.GetWindowText(text);
		std::vector<CString> tags = CVideoLibrary::SplitList(text);
		SortTagsKo(tags);   // 영상 상세 태그는 가나다 순
		m_tagChips.SetTags(tags);
	}
	OnDetailsChanged();
}

void CRuliTissueDlg::OnBnClickedPickTags()
{
	PickNamed(LIST_TAG);
}

void CRuliTissueDlg::UpdateDetailBar()
{
	if (!m_detailBar.GetSafeHwnd())
		return;
	// 화살표는 누르면 상세 화면이 움직일 방향: 오른쪽 상세 - 펼침 ▶ (접기) / 접힘 ◀ (펼치기), 왼쪽 상세는 반대
	const bool pointRight = m_detailLeft ? m_detailCollapsed : !m_detailCollapsed;
	m_detailBar.SetWindowText(pointRight ? L"\x25B6" : L"\x25C0");   // ▶ / ◀
	m_detailBar.SetTooltip(m_detailCollapsed ? L"상세 보기 펼치기" : L"상세 보기 숨기기");
	m_detailBar.Invalidate(FALSE);
}

void CRuliTissueDlg::OnBnClickedDetailBar()
{
	m_detailCollapsed = !m_detailCollapsed;
	AfxGetApp()->WriteProfileInt(L"Settings", L"DetailCollapsed", m_detailCollapsed ? 1 : 0);
	UpdateDetailBar();
	CRect client;
	GetClientRect(&client);
	LayoutControls(client.Width(), client.Height());
	Invalidate(FALSE);
	if (VideoWallActive())
		SyncWallPlayers();   // 격자 폭이 바뀌어 칸 배치가 바뀜
}

void CRuliTissueDlg::OnBnClickedCopyCode()
{
	// 품번 칸 글자를 클립보드로 (앞뒤 공백 제외)
	CString code;
	m_editCode.GetWindowText(code);
	code.Trim();
	if (code.IsEmpty())
	{
		::MessageBeep(MB_ICONWARNING);
		return;
	}
	bool ok = false;
	if (OpenClipboard())
	{
		::EmptyClipboard();
		const size_t bytes = (static_cast<size_t>(code.GetLength()) + 1) * sizeof(wchar_t);
		if (HGLOBAL mem = ::GlobalAlloc(GMEM_MOVEABLE, bytes))
		{
			if (void* p = ::GlobalLock(mem))
			{
				memcpy(p, static_cast<LPCWSTR>(code), bytes);
				::GlobalUnlock(mem);
				ok = ::SetClipboardData(CF_UNICODETEXT, mem) != nullptr;
			}
			if (!ok)
				::GlobalFree(mem);   // 넘기지 못했으면 직접 해제 (넘겼으면 클립보드 소유)
		}
		::CloseClipboard();
	}
	if (ok)
		SetDlgItemText(IDC_STATIC_STATUS, L"품번 '" + code + L"' 을(를) 클립보드에 복사했습니다.");
	else
		::MessageBeep(MB_ICONWARNING);
}
