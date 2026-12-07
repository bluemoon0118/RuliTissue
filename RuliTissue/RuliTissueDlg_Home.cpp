#include "pch.h"
#include "RuliTissueDlgShared.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// 메인 창 - 홈 탭: 홈 보이기 / 숨기기, 오늘의 영상(배너) 고르기, 홈 줄 데이터 만들기, 홈에서 재생 · 오른쪽 클릭 메뉴
//  (CRuliTissueDlg 를 주제별 .cpp 로 나눈 것 - 선언은 RuliTissueDlg.h)

void CRuliTissueDlg::OnBnClickedHome()
{
	if (m_homeOn)
	{
		// 홈에서 [홈]을 다시 누름: 새로 고침 ([랜덤 추천] 줄도 새로) + 맨 위로
		m_homeSeed = ::GetTickCount();
		BuildHomeData(true);
		m_homeView.SetFocus();
		return;
	}
	ShowHome(true);
}

void CRuliTissueDlg::ShowHome(bool on, bool keepState)
{
	if (!m_homeView.GetSafeHwnd())
		return;
	if (on)
	{
		m_homeReturn = false;
		if (m_playerOn)
			ExitPlayer();
		CommitDetails();
		const bool was = m_homeOn;
		m_homeOn = true;
		if (!was && !keepState)
			m_homeSeed = ::GetTickCount();   // [랜덤 추천] 줄은 홈을 열 때마다 새로 (배너는 프로그램이 켜 있는 동안 그대로 - m_homeHero)
		BuildHomeData(!was && !keepState);
		if (!was)
		{
			m_ctrlRects.erase(IDC_HOME_VIEW);
			m_homeView.ShowWindow(SW_SHOW);
		}
		UpdateModeButtons();
		CRect c;
		GetClientRect(&c);
		LayoutControls(c.Width(), c.Height());
		m_homeView.UpdateHeroPreview();   // 보이게 된 뒤 배너 미리보기 시작
		m_homeView.SetFocus();
	}
	else
	{
		if (!m_homeOn)
			return;
		m_homeOn = false;
		m_homeView.StopHeroPreview();
		m_homeView.ShowWindow(SW_HIDE);
		for (HWND h : m_homeHidden)
			if (::IsWindow(h))
				::ShowWindow(h, SW_SHOWNA);
		m_homeHidden.clear();
		UpdateModeButtons();
		UpdateLeftPane();   // 탭 · 보기 상태대로 다시 보이기 / 숨기기 + 배치
	}
}

void CRuliTissueDlg::ApplyHomePane()
{
	if (!m_homeOn || !m_homeView.GetSafeHwnd())
		return;
	if (!m_homeView.IsWindowVisible())
		m_homeView.ShowWindow(SW_SHOW);
	CRect pane;
	m_homeView.GetWindowRect(&pane);
	pane.InflateRect(1, 1);
	const HWND bar = m_scrollBars[13].GetSafeHwnd();   // 홈 세로 스크롤바 (CreateScrollBars)
	for (CWnd* w = GetWindow(GW_CHILD); w; w = w->GetWindow(GW_HWNDNEXT))
	{
		const HWND h = w->GetSafeHwnd();
		if (h == m_homeView.GetSafeHwnd() || h == bar || !w->IsWindowVisible())
			continue;
		CRect r;
		w->GetWindowRect(&r);
		if (r.IsRectEmpty())
			continue;
		CRect u;
		u.UnionRect(pane, r);
		if (u != pane)
			continue;   // 홈 자리 안에 다 들어가는 컨트롤만 (탭 줄 · 아래 버튼 줄은 그대로)
		w->ShowWindow(SW_HIDE);
		if (std::find(m_homeHidden.begin(), m_homeHidden.end(), h) == m_homeHidden.end())
			m_homeHidden.push_back(h);
	}
	for (CDarkScrollBar& sb : m_scrollBars)
		if (sb.GetSafeHwnd() && sb.GetSafeHwnd() != bar)
			sb.Sync();   // 다른 탭 목록의 스크롤바는 바로 숨김 (50ms 타이머를 기다리지 않음)
	m_homeView.SetWindowPos(&CWnd::wndTop, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
	if (bar && ::IsWindowVisible(bar))
		::SetWindowPos(bar, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void CRuliTissueDlg::PickHomeHero(bool next)
{
	// 배너 영상 (아직 안 본 영상 - 별점은 보고 나서 매기므로 쓰지 않음):
	//  ① 즐겨찾기 배우 · 제작사 · 태그가 있는 영상 → ② 없으면 최근 30일 안에 추가된 영상 → ③ 없으면 안 본 영상 전체 → ④ 그것도 없으면 전체
	//  - 처음(next = false)은 무작위 (프로그램을 켤 때마다 다른 영상 - 켜 있는 동안은 탭을 오가도 그대로), [다른 추천]은 같은 후보 안에서 지금과 다른 영상을 무작위로
	const int n = static_cast<int>(m_lib.items.size());
	auto lowerSet = [](const std::vector<NamedInfo>& list)
	{
		std::set<CString> s;
		for (const NamedInfo& x : list)
			if (x.favorite && !x.name.IsEmpty())
			{
				CString k = x.name;
				k.MakeLower();
				s.insert(k);
			}
		return s;
	};
	std::set<CString> favActors;
	for (const ActorInfo& a : m_lib.actors)
		if (a.favorite)
		{
			CString k = a.name;
			k.MakeLower();
			favActors.insert(k);
		}
	const std::set<CString> favStudios = lowerSet(m_lib.studios);
	const std::set<CString> favTags = lowerSet(m_lib.tagInfos);
	// 즐겨찾기 이유 (배우 → 제작사 → 태그 순, 없으면 빈 문자열)
	auto favReason = [&](const VideoItem& v) -> CString
	{
		for (const CString& name : HomeSplitNames(v.actors))
		{
			CString k = name;
			k.MakeLower();
			if (favActors.count(k))
			{
				CString r;
				r.Format(L"즐겨찾기 배우 %s 의 영상입니다.", static_cast<LPCWSTR>(name));
				return r;
			}
		}
		if (!v.studio.IsEmpty())
		{
			CString k = v.studio;
			k.Trim();
			k.MakeLower();
			if (favStudios.count(k))
			{
				CString r;
				r.Format(L"즐겨찾기 제작사 %s 의 영상입니다.", static_cast<LPCWSTR>(v.studio));
				return r;
			}
		}
		for (const CString& tag : HomeSplitNames(v.tags))
		{
			CString k = tag;
			k.MakeLower();
			if (favTags.count(k))
			{
				CString r;
				r.Format(L"즐겨찾기 태그 '%s' 가 붙은 영상입니다.", static_cast<LPCWSTR>(tag));
				return r;
			}
		}
		return CString();
	};
	FILETIME nowFt = {};
	::GetSystemTimeAsFileTime(&nowFt);
	const ULONGLONG nowU = (static_cast<ULONGLONG>(nowFt.dwHighDateTime) << 32) | nowFt.dwLowDateTime;
	const ULONGLONG kRecent = 864000000000ULL * 30;   // 30일 (100ns 단위)
	std::vector<int> fav, recent, unplayed, all;
	for (int i = 0; i < n; ++i)
	{
		if (IsItemOffline(i))
			continue;
		CString key;
		int num = 0;
		if (CVideoLibrary::PartGroupKey(m_lib.items[i].path, key, num) && num > 1)
			continue;   // 나눠진 영상은 첫 파트만
		const VideoItem& v = m_lib.items[i];
		all.push_back(i);
		if (v.playCount != 0)
			continue;
		unplayed.push_back(i);
		if (!favReason(v).IsEmpty())
			fav.push_back(i);
		else if (v.modified && nowU > v.modified && nowU - v.modified < kRecent)
			recent.push_back(i);
	}
	const int tier = !fav.empty() ? 0 : (!recent.empty() ? 1 : (!unplayed.empty() ? 2 : 3));
	const std::vector<int>& pool = tier == 0 ? fav : (tier == 1 ? recent : (tier == 2 ? unplayed : all));
	m_homeHeroReason.Empty();
	if (pool.empty())
	{
		m_homeHero = -1;
		return;
	}
	static std::mt19937 rng(static_cast<unsigned>(::GetTickCount64() ^ (::GetCurrentProcessId() << 16)));   // 켤 때마다 다른 순서
	int pick = pool[rng() % pool.size()];
	if (next && pool.size() > 1)
	{
		while (pick == m_homeHero)
			pick = pool[rng() % pool.size()];
	}
	m_homeHero = pick;
	const VideoItem& v = m_lib.items[pick];
	if (tier == 0)
		m_homeHeroReason = favReason(v) + L" 아직 안 봤습니다.";
	else if (tier == 1)
		m_homeHeroReason = L"최근에 추가했는데 아직 안 본 영상입니다.";
	else if (tier == 2)
		m_homeHeroReason = L"아직 안 본 영상 중에서 골랐습니다.";
	else
		m_homeHeroReason = L"라이브러리에서 무작위로 골랐습니다.";
}

CHomeView::Hero CRuliTissueDlg::MakeHomeHero(int idx) const
{
	CHomeView::Hero h;
	if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()))
		return h;
	const VideoItem& v = m_lib.items[idx];
	h.item = idx;
	h.label = L"오늘의 추천";
	h.title = v.title.IsEmpty() ? v.FileName() : v.title;
	CString meta;
	for (const CString* s : { &v.code, &v.studio, &v.release })
	{
		if (s->IsEmpty())
			continue;
		if (!meta.IsEmpty())
			meta += L"  ·  ";
		meta += *s;
	}
	h.meta = meta;
	h.rating = v.rating;
	// 배우: 한 명에 한 줄, 이름 하나 - 이 영상에 출연할 때 쓴 이름(참여 별칭 · 배우 칸에 적힌 별칭)이 있으면 그것, 없으면 지금 이름(대표 이름)
	//  같은 배우는 한 번, 등록 안 된 이름은 그대로 (영문 · 일본어 이름은 대표 이름에 들어 있으면 그대로 보임)
	//  배너 줄 수 최대(CHomeView::kHeroActorLines)를 넘으면 마지막 줄은 "외 N명"
	std::vector<CString> lines;
	{
		const std::vector<CString> credited = CVideoLibrary::SplitList(v.actorAliases);   // 이 작품에서 배우가 쓴 별칭
		std::set<int> seen;
		for (const CString& a : CVideoLibrary::SplitList(v.actors))
		{
			const int ai = m_lib.FindActorByAnyName(a);
			if (ai < 0)
			{
				lines.push_back(a);
				continue;
			}
			if (!seen.insert(ai).second)
				continue;
			const ActorInfo& info = m_lib.actors[ai];
			CString s = info.name;   // 지금 이름
			for (const CString& c : credited)   // 이 영상에서 쓴 이름이 있으면 그것
				if (m_lib.FindActorByAnyName(c) == ai)
				{
					s = c;
					break;
				}
			if (s == info.name && a.CompareNoCase(info.name) != 0)
				s = a;   // 배우 칸에 별칭으로 적혀 있으면 그것도 이 영상에서 쓴 이름
			lines.push_back(s);
		}
	}
	const int maxLines = CHomeView::kHeroActorLines;
	const int n = static_cast<int>(lines.size());
	const int shown = (n > maxLines) ? maxLines - 1 : n;
	CString actors;
	for (int i = 0; i < shown; ++i)
	{
		if (!actors.IsEmpty())
			actors += L"\n";
		actors += lines[i];
	}
	if (n > shown)
	{
		CString more;
		more.Format(L"외 %d명", n - shown);
		actors += L"\n" + more;
	}
	h.actors = actors;
	h.reason = m_homeHeroReason;
	return h;
}

void CRuliTissueDlg::BuildHomeData(bool resetScroll)
{
	if (!m_homeView.GetSafeHwnd())
		return;
	const int n = static_cast<int>(m_lib.items.size());
	const size_t kMax = static_cast<size_t>(HomeConfig::Cards());   // 줄마다 카드 수 (설정 [홈])
	// 보일 카드 줄 (설정 [홈] - 체크 · 순서), 줄마다 그 키(rowKey)로 만들어 두고 끝에서 순서대로 모음
	const std::vector<HomeConfig::RowSetting> rowSettings = HomeConfig::LoadRows();
	std::set<CString> rowOn;
	for (const HomeConfig::RowSetting& rs : rowSettings)
		if (rs.on)
			rowOn.insert(rs.key);
	CString rowKey;

	// 보일 영상: 연결 안 된 이동식 디스크 영상은 빼고, 나눠진 영상(파트)은 첫 파트만
	std::vector<char> ok(n, 0);
	std::map<int, std::vector<int>> partsOf;   // 첫 파트 → 파트들 (2개 이상)
	{
		std::vector<CString> keys(n);
		std::map<CString, std::pair<int, int>> first;   // 묶음 키 → (가장 작은 순번, 그 영상)
		std::map<CString, int> count;
		for (int i = 0; i < n; ++i)
		{
			if (IsItemOffline(i))
				continue;
			ok[i] = 1;
			CString k;
			int num = 0;
			if (CVideoLibrary::PartGroupKey(m_lib.items[i].path, k, num))
			{
				keys[i] = k;
				++count[k];
				auto it = first.find(k);
				if (it == first.end() || num < it->second.first)
					first[k] = { num, i };
			}
		}
		// 분할 영상 묶음: 첫 파트 → 파트들 (순번 순, 패키지 모양 팝업 카드의 파트 칸)
		std::map<CString, std::vector<std::pair<int, int>>> groups;   // 묶음 키 → (순번, 영상)
		for (int i = 0; i < n; ++i)
			if (ok[i] && !keys[i].IsEmpty() && count[keys[i]] >= 2)
			{
				CString k;
				int num = 0;
				CVideoLibrary::PartGroupKey(m_lib.items[i].path, k, num);
				groups[keys[i]].push_back({ num, i });
			}
		for (auto& kv : groups)
		{
			std::stable_sort(kv.second.begin(), kv.second.end(), [](const std::pair<int, int>& a, const std::pair<int, int>& b) { return a.first < b.first; });
			std::vector<int>& dst = partsOf[first[kv.first].second];
			for (const auto& pr : kv.second)
				dst.push_back(pr.second);
		}
		for (int i = 0; i < n; ++i)
			if (ok[i] && !keys[i].IsEmpty() && count[keys[i]] >= 2 && first[keys[i]].second != i)
				ok[i] = 0;
	}

	std::set<CString> favActors;
	for (const ActorInfo& a : m_lib.actors)
		if (a.favorite)
		{
			CString k = a.name;
			k.MakeLower();
			favActors.insert(k);
		}

	// 날짜
	SYSTEMTIME nowSt = {};
	::GetLocalTime(&nowSt);
	FILETIME nowFt = {};
	::GetSystemTimeAsFileTime(&nowFt);
	const ULONGLONG nowU = (static_cast<ULONGLONG>(nowFt.dwHighDateTime) << 32) | nowFt.dwLowDateTime;
	const ULONGLONG kDay = 864000000000ULL;   // 100ns 단위 하루
	auto fileDate = [](ULONGLONG ft) -> CString
	{
		if (!ft)
			return CString();
		FILETIME f = { static_cast<DWORD>(ft & 0xFFFFFFFFULL), static_cast<DWORD>(ft >> 32) };
		FILETIME lf = {};
		SYSTEMTIME st = {};
		if (!::FileTimeToLocalFileTime(&f, &lf) || !::FileTimeToSystemTime(&lf, &st))
			return CString();
		CString s;
		s.Format(L"%04d-%02d-%02d", st.wYear, st.wMonth, st.wDay);
		return s;
	};

	auto makeCard = [this, &partsOf](int i)
	{
		const VideoItem& v = m_lib.items[i];
		CHomeView::Card c;
		c.item = i;
		c.code = !v.code.IsEmpty() ? v.code : (!v.title.IsEmpty() ? v.title : v.FileName());
		const std::vector<CString> a = HomeSplitNames(v.actors);
		if (a.empty())
			c.actors = L"배우 정보 없음";
		else
		{
			c.actors = a[0];
			if (a.size() > 1)
				c.actors += L", " + a[1];
			if (a.size() > 2)
			{
				CString more;
				more.Format(L" 외 %d명", static_cast<int>(a.size()) - 2);
				c.actors += more;
			}
		}
		c.rating = v.rating;
		c.plays = v.playCount;
		c.title = v.title.IsEmpty() ? v.FileName() : v.title;   // 패키지 모양 팝업 카드
		auto pit = partsOf.find(i);
		if (pit != partsOf.end())
			c.parts = pit->second;   // 분할 영상: 팝업 카드 커버의 파트 칸
		c.release = v.release;
		c.studio = v.studio;
		return c;
	};
	std::map<CString, std::vector<CHomeView::Row>> rowsByKey;
	auto addRow = [&](const CString& title, const CString& hint, const std::vector<int>& idx, const std::function<void(CHomeView::Card&, int)>& fill)
	{
		if (idx.empty() || !rowOn.count(rowKey))
			return;
		CHomeView::Row r;
		r.title = title;
		r.hint = hint;
		for (size_t k = 0; k < idx.size() && k < kMax; ++k)
		{
			CHomeView::Card c = makeCard(idx[k]);
			if (fill)
				fill(c, idx[k]);
			r.cards.push_back(std::move(c));
		}
		rowsByKey[rowKey].push_back(std::move(r));
	};
	auto releaseExtra = [this](CHomeView::Card& c, int i) { c.extra = m_lib.items[i].release; };
	auto byReleaseDesc = [this](int a, int b)
	{
		const VideoItem& x = m_lib.items[a];
		const VideoItem& y = m_lib.items[b];
		if (x.release.IsEmpty() != y.release.IsEmpty())
			return !x.release.IsEmpty();   // 발매일 없는 영상은 뒤로
		if (x.release != y.release)
			return x.release > y.release;
		return x.modified > y.modified;
	};
	auto hasFavActor = [&favActors](const VideoItem& v)
	{
		for (const CString& name : HomeSplitNames(v.actors))
		{
			CString k = name;
			k.MakeLower();
			if (favActors.count(k))
				return true;
		}
		return false;
	};

	// 1) 이어 보기: 내장 플레이어가 위치를 기억한 영상 (레지스트리 PlayerResume\<경로 해시> = "위치|길이"), 최근 재생 순
	rowKey = L"resume";
	if (rowOn.count(rowKey))
	{
		std::map<CString, std::pair<double, double>> resume;
		if (AfxGetApp()->GetProfileInt(L"Settings", L"PlayerResumeOn", 1))
		{
			if (HKEY hk = AfxGetApp()->GetSectionKey(L"PlayerResume"))
			{
				for (DWORD k = 0;; ++k)
				{
					wchar_t name[64] = {};
					DWORD nameLen = _countof(name);
					wchar_t data[128] = {};
					DWORD dataLen = sizeof(data) - sizeof(wchar_t);
					DWORD type = 0;
					const LONG res = ::RegEnumValueW(hk, k, name, &nameLen, nullptr, &type, reinterpret_cast<LPBYTE>(data), &dataLen);
					if (res == ERROR_NO_MORE_ITEMS)
						break;
					if (res != ERROR_SUCCESS || type != REG_SZ)
						continue;
					const CString s(data);
					const int bar = s.Find(L'|');
					CString key(name);
					key.MakeUpper();
					resume[key] = { _wtof(s), bar >= 0 ? _wtof(s.Mid(bar + 1)) : 0.0 };
				}
				::RegCloseKey(hk);
			}
		}
		std::vector<int> v;
		if (!resume.empty())
			for (int i = 0; i < n; ++i)
				if (ok[i] && resume.count(ResumeKey(m_lib.items[i].path)))
					v.push_back(i);
		std::stable_sort(v.begin(), v.end(), [this](int a, int b) { return m_lib.items[a].lastPlayed > m_lib.items[b].lastPlayed; });
		addRow(L"이어 보기", L"보다가 멈춘 영상 · 마지막 위치부터", v, [&](CHomeView::Card& c, int i)
		{
			const auto it = resume.find(ResumeKey(m_lib.items[i].path));
			if (it == resume.end())
				return;
			const double pos = it->second.first;
			double dur = it->second.second;
			if (dur <= 0.0)
			{
				// 예전 기록 (위치만): 재생 시간은 카드 캐시에서 - 없으면 백그라운드 읽기만 요청 (다음에 홈을 만들 때 표시)
				//  (예전에는 화면 스레드에서 영상 파일을 직접 열어서, 잠든 디스크면 시작할 때 멈췄음)
				if (const CMediaInfoLabel::Info* mi = CardMediaInfo(m_lib.items[i].path))
					dur = static_cast<double>(mi->duration100ns) / 1e7;
			}
			CString t;
			if (dur > 0.0)
			{
				c.progress = pos / dur;
				t.Format(L"%d분 남음", (std::max)(1, static_cast<int>((dur - pos) / 60.0 + 0.5)));
			}
			else
			{
				c.progress = 0.0;
				t.Format(L"%d분부터", static_cast<int>(pos / 60.0));
			}
			c.extra = t;
		});
	}

	// 2) 최근 추가: 파일 날짜가 최근인 순 (7일 안이면 NEW)
	rowKey = L"recent";
	if (rowOn.count(rowKey))
	{
		std::vector<int> v;
		for (int i = 0; i < n; ++i)
			if (ok[i])
				v.push_back(i);
		std::stable_sort(v.begin(), v.end(), [this](int a, int b) { return m_lib.items[a].modified > m_lib.items[b].modified; });
		addRow(L"최근 추가", L"파일 날짜가 최근인 영상", v, [&](CHomeView::Card& c, int i)
		{
			const ULONGLONG m = m_lib.items[i].modified;
			c.extra = fileDate(m);
			if (m && nowU > m && nowU - m < kDay * 7)
				c.badge = L"NEW";
		});
	}

	// 3) 즐겨찾기 배우 신작: 즐겨찾기 배우가 나온 영상, 발매일 최신 순
	rowKey = L"favactor";
	if (rowOn.count(rowKey) && !favActors.empty())
	{
		std::vector<int> v;
		for (int i = 0; i < n; ++i)
			if (ok[i] && hasFavActor(m_lib.items[i]))
				v.push_back(i);
		std::stable_sort(v.begin(), v.end(), byReleaseDesc);
		addRow(L"즐겨찾기 배우 신작", L"즐겨찾기한 배우의 최신 발매작", v, releaseExtra);
	}

	// 4) 다시 보기 좋은 영상 (키는 예전 그대로 toprated): 별점 4점 이상이면서 마지막 재생이 30일 넘게 지났거나 재생 기록이 없는 영상, 별점 높은 순
	//  (별점은 보고 나서 매기므로 "별점 높은데 안 본 영상"은 다른 데서 봤을 가능성이 커서 "다시 보기"로)
	rowKey = L"toprated";
	if (rowOn.count(rowKey))
	{
		const CString cutoff = fileDate(nowU - kDay * 30);
		std::vector<int> v;
		for (int i = 0; i < n; ++i)
		{
			const VideoItem& it = m_lib.items[i];
			if (ok[i] && it.rating >= 8 && (it.lastPlayed.IsEmpty() || it.lastPlayed.Left(10) < cutoff))
				v.push_back(i);
		}
		std::stable_sort(v.begin(), v.end(), [&](int a, int b)
		{
			if (m_lib.items[a].rating != m_lib.items[b].rating)
				return m_lib.items[a].rating > m_lib.items[b].rating;
			return m_lib.items[a].lastPlayed < m_lib.items[b].lastPlayed;   // 같은 별점이면 오래 안 본 순
		});
		addRow(L"다시 보기 좋은 영상", L"별점 4점 이상 · 마지막 재생 30일 넘게 (또는 기록 없음)", v, [this](CHomeView::Card& c, int i)
		{
			const CString& lp = m_lib.items[i].lastPlayed;
			c.extra = lp.IsEmpty() ? CString(L"기록 없음") : lp.Left(10);
		});
	}

	// 5) 오랫동안 안 본 영상: 본 적은 있지만 마지막 재생이 30일 넘게 지난 영상, 오래된 순
	//  별점 4점 이상은 [다시 보기 좋은 영상] 줄에 (그 줄이 켜져 있을 때 - 겹치지 않게)
	rowKey = L"longago";
	if (rowOn.count(rowKey))
	{
		const CString cutoff = fileDate(nowU - kDay * 30);
		const bool rewatchOn = rowOn.count(L"toprated") != 0;
		std::vector<int> v;
		for (int i = 0; i < n; ++i)
		{
			const VideoItem& it = m_lib.items[i];
			if (ok[i] && it.playCount > 0 && !it.lastPlayed.IsEmpty() && it.lastPlayed.Left(10) < cutoff && !(rewatchOn && it.rating >= 8))
				v.push_back(i);
		}
		std::stable_sort(v.begin(), v.end(), [this](int a, int b) { return m_lib.items[a].lastPlayed < m_lib.items[b].lastPlayed; });
		addRow(L"오랫동안 안 본 영상", L"마지막 재생이 오래된 순 (30일 넘게)", v, [this](CHomeView::Card& c, int i) { c.extra = m_lib.items[i].lastPlayed.Left(10); });
	}

	// 6) 자주 본 영상: 2번 넘게 본 영상, 재생 횟수 많은 순
	rowKey = L"frequent";
	if (rowOn.count(rowKey))
	{
		std::vector<int> v;
		for (int i = 0; i < n; ++i)
			if (ok[i] && m_lib.items[i].playCount >= 2)
				v.push_back(i);
		std::stable_sort(v.begin(), v.end(), [this](int a, int b)
		{
			if (m_lib.items[a].playCount != m_lib.items[b].playCount)
				return m_lib.items[a].playCount > m_lib.items[b].playCount;
			return m_lib.items[a].lastPlayed > m_lib.items[b].lastPlayed;
		});
		addRow(L"자주 본 영상", L"재생 횟수가 많은 순", v, [this](CHomeView::Card& c, int i) { c.extra = m_lib.items[i].lastPlayed.Left(10); });
	}

	// 7) 즐겨찾기 태그 · 컬렉션마다 한 줄 (합쳐 6줄까지), 발매일 최신 순
	rowKey = L"favtags";
	if (rowOn.count(rowKey))
	{
		int extraRows = 0;
		for (const NamedInfo& t : m_lib.tagInfos)
		{
			if (!t.favorite || t.name.IsEmpty() || extraRows >= 6)
				continue;
			std::vector<int> v;
			for (int i = 0; i < n; ++i)
			{
				if (!ok[i])
					continue;
				for (const CString& tag : HomeSplitNames(m_lib.items[i].tags))
					if (tag.CompareNoCase(t.name) == 0)
					{
						v.push_back(i);
						break;
					}
			}
			if (v.empty())
				continue;
			std::stable_sort(v.begin(), v.end(), byReleaseDesc);
			addRow(L"태그: " + t.name, L"즐겨찾기한 태그", v, releaseExtra);
			++extraRows;
		}
		for (const NamedInfo& col : m_lib.collectionInfos)
		{
			if (!col.favorite || col.name.IsEmpty() || extraRows >= 6)
				continue;
			std::vector<int> v;
			for (int i = 0; i < n; ++i)
				if (ok[i] && m_lib.InCollection(m_lib.items[i], col.name))
					v.push_back(i);
			if (v.empty())
				continue;
			std::stable_sort(v.begin(), v.end(), byReleaseDesc);
			addRow(L"컬렉션: " + col.name, L"즐겨찾기한 컬렉션", v, releaseExtra);
			++extraRows;
		}
	}

	// 8) 랜덤 추천: 홈을 열 때마다 바뀜
	rowKey = L"random";
	if (rowOn.count(rowKey))
	{
		std::vector<int> v;
		for (int i = 0; i < n; ++i)
			if (ok[i])
				v.push_back(i);
		std::mt19937 rng(m_homeSeed);
		std::shuffle(v.begin(), v.end(), rng);
		if (v.size() > kMax)
			v.resize(kMax);
		addRow(L"랜덤 추천", L"홈을 열 때마다 바뀜", v, releaseExtra);
	}

	// 설정 순서대로 모음
	std::vector<CHomeView::Row> rows;
	for (const HomeConfig::RowSetting& rs : rowSettings)
	{
		auto it = rowsByKey.find(rs.key);
		if (it != rowsByKey.end())
			for (CHomeView::Row& r : it->second)
				rows.push_back(std::move(r));
	}

	// 한눈에 보기 (설정 [홈]에서 끌 수 있음)
	std::vector<CHomeView::Stat> stats;
	if (n > 0 && HomeConfig::Stats())
	{
		int pending = 0, unplayed = 0, thisMonth = 0, lastMonth = 0;
		CString ym, pym;
		ym.Format(L"%04d-%02d", nowSt.wYear, nowSt.wMonth);
		{
			int py = nowSt.wYear, pm = nowSt.wMonth - 1;
			if (pm == 0)
			{
				pm = 12;
				--py;
			}
			pym.Format(L"%04d-%02d", py, pm);
		}
		for (const VideoItem& v : m_lib.items)
		{
			if (v.pending)
				++pending;
			if (v.playCount == 0)
				++unplayed;
			const CString m = v.lastPlayed.Left(7);
			if (m == ym)
				++thisMonth;
			else if (m == pym)
				++lastMonth;
		}
		CHomeView::Stat s;
		s.label = L"전체 영상";
		s.value.Format(L"%d편", n);
		if (pending > 0)
			s.sub.Format(L"임시 항목 %d개 포함", pending);
		else
			s.sub.Format(L"등록 폴더 %d개", static_cast<int>(m_lib.folders.size()));
		stats.push_back(s);

		s = CHomeView::Stat();
		s.label = L"안 본 영상";
		s.value.Format(L"%d편", unplayed);
		s.sub.Format(L"전체의 %d%%", unplayed * 100 / n);
		stats.push_back(s);

		s = CHomeView::Stat();
		s.label = L"이번 달 본 영상";
		s.value.Format(L"%d편", thisMonth);
		s.sub.Format(L"지난달 %d편 (마지막 재생 기준)", lastMonth);
		stats.push_back(s);

		// 등록 폴더가 있는 디스크의 남은 공간 합계 (같은 디스크는 한 번만)
		std::set<CString> vols;
		ULONGLONG freeSum = 0, totalSum = 0;
		int disks = 0;
		for (const CString& f : m_lib.folders)
		{
			wchar_t vol[MAX_PATH] = {};
			if (!::GetVolumePathNameW(f, vol, MAX_PATH))
				continue;
			CString key(vol);
			key.MakeLower();
			if (!vols.insert(key).second)
				continue;
			ULARGE_INTEGER fr = {}, tot = {};
			if (::GetDiskFreeSpaceExW(vol, &fr, &tot, nullptr))
			{
				freeSum += fr.QuadPart;
				totalSum += tot.QuadPart;
				++disks;
			}
		}
		s = CHomeView::Stat();
		s.label = L"남은 저장 공간";
		s.value = disks > 0 ? HomeBytesText(freeSum) : CString(L"-");
		s.sub.Format(L"등록 폴더 디스크 %d개 · 전체 %s", disks, static_cast<LPCWSTR>(HomeBytesText(totalSum)));
		stats.push_back(s);
	}

	// 배너 (오늘의 추천 - 설정 [홈]에서 끌 수 있음)
	CHomeView::Hero hero;
	if (HomeConfig::Hero())
	{
		if (m_homeHero < 0 || m_homeHero >= n || !ok[m_homeHero])
			PickHomeHero(false);
		hero = MakeHomeHero(m_homeHero);
	}
	m_homeView.SetHeroStyle(HomeConfig::HeroStyle());
	m_homeView.SetHeroOverlay(HomeConfig::HeroOverlay());
	m_homeView.SetRowStyle(HomeConfig::RowStyle());
	m_homeView.SetData(std::move(hero), std::move(rows), std::move(stats), resetScroll);
	m_homeView.SetHeroPreview(HomeConfig::Hero() ? HomeHeroPreviewFile() : CString());
}

CString CRuliTissueDlg::HomeHeroPreviewFile() const
{
	if (!HomeConfig::HeroPreview() || m_homeHero < 0 || m_homeHero >= static_cast<int>(m_lib.items.size()) || IsItemOffline(m_homeHero))
		return CString();
	const CString file = PreviewFileOf(m_homeHero);
	return ::PathFileExistsW(file) ? file : CString();
}

void CRuliTissueDlg::PlayFromHome(int idx)
{
	if (idx < 0 || idx >= static_cast<int>(m_lib.items.size()) || IsItemOffline(idx))
		return;
	const CString path = m_lib.items[idx].path;
	if (!::PathFileExistsW(path))
	{
		AfxMessageBox(L"파일이 존재하지 않습니다.\n[새로고침]으로 목록을 갱신하세요.", MB_ICONWARNING);
		return;
	}
	if (BuiltinPlayerEnabled() && CMpvPlayer::Available())
	{
		// 내장 플레이어: 영상 탭에서 그 영상을 고르고(오른쪽 상세 = 그 영상) 재생 → [◀ 목록] · Esc 로 홈으로
		ShowHome(false);
		GoToVideoPath(path);
		m_homeReturn = true;
		EnterPlayer(idx);
		return;
	}
	OpenExternal(idx);
	BuildHomeData(false);   // 재생 기록 반영 (자주 본 영상 · 안 본 영상 수)
}

void CRuliTissueDlg::HomeContextMenu(int idx, CPoint screen)
{
	enum { C_PLAY = 1, C_DETAIL, C_EXPLORER, C_REFRESH };
	const bool valid = idx >= 0 && idx < static_cast<int>(m_lib.items.size());
	const UINT ro = (valid && IsItemOffline(idx)) ? MF_GRAYED : 0;
	CMenu menu;
	menu.CreatePopupMenu();
	if (valid)
	{
		menu.AppendMenu(MF_STRING | ro, C_PLAY, L"재생");
		menu.AppendMenu(MF_STRING, C_DETAIL, L"영상 탭에서 보기");
		menu.AppendMenu(MF_STRING | ro, C_EXPLORER, L"탐색기에서 보기");
		menu.AppendMenu(MF_SEPARATOR);
	}
	menu.AppendMenu(MF_STRING, C_REFRESH, L"홈 새로 고침 (F5)");
	const UINT cmd = DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY, screen.x, screen.y, this);
	switch (cmd)
	{
	case C_PLAY:     PlayFromHome(idx); break;
	case C_DETAIL:   GoToVideoPath(m_lib.items[idx].path); break;
	case C_EXPLORER: HomeSelectInExplorer(m_hWnd, m_lib.items[idx].path); break;
	case C_REFRESH:  BuildHomeData(false); break;
	}
}
