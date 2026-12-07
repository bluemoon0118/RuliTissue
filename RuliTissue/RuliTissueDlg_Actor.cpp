#include "pch.h"
#include "RuliTissueDlgShared.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// 메인 창 - 배우: 배우 탭 격자 · [트리맵] · 성별 / 보기 버튼, 배우 상세 칸, 출연작 화면([격자] / [연도별]) 들어가기 / 나가기,
//  배우 체크 · 삭제 · 합치기 · 새 배우, 영상 상세의 배우 칩(역할 · 별칭 · 고르기), 출연 배우 카드 팝업
//  (CRuliTissueDlg 를 주제별 .cpp 로 나눈 것 - 선언은 RuliTissueDlg.h)

void CRuliTissueDlg::OpenActorManager(const CString& selectName)
{
	CommitDetails();

	const CString prevSel = m_actorSelName;   // 배우 탭에서 선택하던 배우 (이름이 바뀌어도 다시 찾기 위해)
	CActorDlg dlg(m_lib, selectName, this);
	dlg.DoModal();
	if (!dlg.m_changed)
		return;

	// 대표 이름이 바뀌었으면(이름 콤보에서 다른 별칭을 골라 저장) 예전 이름은 별칭이 되므로 별칭으로 다시 찾아 선택 유지
	//  - 그대로 두면 선택이 풀려 배우 탭 오른쪽 사진/정보가 비어 보였음
	if (!prevSel.IsEmpty() && m_lib.FindActor(prevSel) < 0)
	{
		const int idx = m_lib.FindActorByAnyName(prevSel);
		if (idx >= 0)
			m_actorSelName = m_lib.actors[idx].name;
	}

	// 배우 이름 변경/삭제가 동영상에도 반영되었을 수 있으므로 화면 갱신
	m_lib.NormalizeAllVideoActors();   // 새로 등록한 별칭으로 적힌 배우 → 배우 이름 + 참여 별칭
	m_lib.Save();
	const int cur = m_curItem;
	ResetThumbnails();   // 배우 사진이 바뀌었을 수 있음
	if (m_mode == MODE_ACTOR && !m_drill.IsEmpty() && m_lib.FindActor(m_drill) < 0)
	{
		BackToList();   // 보고 있던 배우가 삭제/이름 변경됨
		return;
	}
	RebuildCategories();
	if (IsActorGridMode())
		ShowActorInfo(SelectedActorIndex());
	ApplyFilter();
	if (cur >= 0 && cur == m_curItem)
		ShowDetails(cur);
	m_list.Invalidate(FALSE);
	m_grid.Invalidate(FALSE);
}

void CRuliTissueDlg::OnBnClickedActors()
{
	// [목록 관리 ▾] → 배우 / 스튜디오 / 태그 (열린 채로 다시 누르면 닫힘)
	if (DarkMenu::ClosedByClickOn(GetDlgItem(IDC_BTN_ACTORS)->GetSafeHwnd()))
		return;   // 이 버튼을 눌러 메뉴를 닫았음 - 그 클릭으로 다시 열지 않음
	CMenu menu;
	menu.CreatePopupMenu();
	menu.AppendMenu(MF_STRING, ID_MANAGE_ACTORS,  L"배우 관리...");
	menu.AppendMenu(MF_STRING, ID_MANAGE_STUDIOS, L"제작사 관리...");
	menu.AppendMenu(MF_STRING, ID_MANAGE_TAGS,    L"태그 관리...");
	menu.AppendMenu(MF_STRING, ID_MANAGE_SERIES,  L"품번 관리...");   // 배우 · 제작사 · 태그와 한 묶음 (바코드 아이콘)
	CRect rc;
	GetDlgItem(IDC_BTN_ACTORS)->GetWindowRect(&rc);
	DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_LEFTBUTTON, rc.left, rc.bottom, this);
}

void CRuliTissueDlg::OnManageActors()
{
	CString select;
	if (!m_drill.IsEmpty())
		select = m_drill;
	else if (IsActorGridMode() && SelectedActorIndex() >= 0)
		select = m_lib.actors[SelectedActorIndex()].name;
	OpenActorManager(select);
}

void CRuliTissueDlg::ApplyDefaultAliases(const CString& oldActors, const CString& newActors)
{
	// 새로 추가된 배우(칩 입력, 배우 선택 창)는 그 배우의 마지막 고른 별칭을 이 작품의 별칭으로 넣음
	std::vector<int> before;
	for (const CString& n : CVideoLibrary::SplitList(oldActors))
		before.push_back(m_lib.FindActorByAnyName(n));
	CString credited;
	m_editVAliases.GetWindowText(credited);
	std::vector<CString> list = CVideoLibrary::SplitList(credited);
	bool changed = false;
	for (const CString& n : CVideoLibrary::SplitList(newActors))
	{
		const int idx = m_lib.FindActorByAnyName(n);
		if (idx < 0 || std::find(before.begin(), before.end(), idx) != before.end())
			continue;
		const ActorInfo& a = m_lib.actors[idx];
		if (n.CompareNoCase(a.name) != 0)
			continue;   // 별칭으로 직접 입력했으면 그 별칭 그대로
		if (a.lastAlias.IsEmpty() || a.lastAlias.CompareNoCase(a.name) == 0)
			continue;
		bool valid = false;
		for (const CString& al : CVideoLibrary::SplitList(a.aliases))
			if (al.CompareNoCase(a.lastAlias) == 0) { valid = true; break; }
		if (!valid)
			continue;
		bool has = false;
		for (const CString& al : list)
			if (m_lib.FindActorByAnyName(al) == idx) { has = true; break; }
		if (has)
			continue;
		list.push_back(a.lastAlias);
		changed = true;
	}
	if (changed)
		m_editVAliases.SetWindowText(CVideoLibrary::JoinList(list));   // EN_CHANGE → 칩 갱신
}

CString CRuliTissueDlg::ActorChipDisplay(const CString& tag)
{
	const int idx = m_lib.FindActorByAnyName(tag);
	if (idx < 0)
		return tag;
	// 1) 이 작품에서 고른 별칭 (숨긴 별칭 칸 중 이 배우의 것, 마지막 것)
	CString credited;
	m_editVAliases.GetWindowText(credited);
	CString pick;
	for (const CString& al : CVideoLibrary::SplitList(credited))
		if (m_lib.FindActorByAnyName(al) == idx)
			pick = al;
	if (!pick.IsEmpty())
		return pick;
	// 2) 칩이 별칭으로 적혀 있으면(저장 전) 그 별칭, 3) 배우 대표 이름
	return tag;
}

COLORREF CRuliTissueDlg::RoleChipColor(int role)
{
	switch (role)
	{
	case CVideoLibrary::ROLE_MAIN:    return RGB(0xF4, 0xC8, 0x5A);   // 주연: 금색
	case CVideoLibrary::ROLE_SUPPORT: return RGB(0x9C, 0xC9, 0xEE);   // 조연: 하늘색
	case CVideoLibrary::ROLE_MINOR:   return RGB(0xB6, 0xDE, 0x9A);   // 단역: 연두
	case CVideoLibrary::ROLE_CAMEO:   return RGB(0xD4, 0xB8, 0xF2);   // 카메오: 연보라
	}
	return CLR_INVALID;   // 알 수 없음: 지금 칩 색
}

int CRuliTissueDlg::ActorChipRole(const CString& tag) const
{
	if (m_curItem < 0 || m_curItem >= static_cast<int>(m_lib.items.size()))
		return CVideoLibrary::ROLE_UNKNOWN;
	const int idx = m_lib.FindActorByAnyName(tag);
	return CVideoLibrary::RoleOf(m_lib.items[m_curItem], idx >= 0 ? m_lib.actors[idx].name : tag);
}

std::vector<CString> CRuliTissueDlg::SortActorsByRole(const std::vector<CString>& tags) const
{
	// 기존 순서(배우 칸 순서) 위에 역할 순서: 주연 → 조연 → 단역 → 카메오 → 알 수 없음
	auto rank = [this](const CString& t)
	{
		const int r = ActorChipRole(t);
		return CVideoLibrary::ValidRole(r) ? r : CVideoLibrary::ROLE_LAST + 1;   // 역할 번호 = 순서
	};
	std::vector<CString> out = tags;
	std::stable_sort(out.begin(), out.end(), [&](const CString& a, const CString& b) { return rank(a) < rank(b); });
	return out;
}

void CRuliTissueDlg::SetActorChipRole(const CString& tag, int role)
{
	if (m_curItem < 0 || m_curItem >= static_cast<int>(m_lib.items.size()) || IsItemOffline(m_curItem))
		return;
	CommitDetails();   // 편집 중인 배우 칸 먼저 저장 (별칭 표기 → 배우 이름)
	if (m_curItem < 0 || m_curItem >= static_cast<int>(m_lib.items.size()))
		return;
	VideoItem& v = m_lib.items[m_curItem];
	const int idx = m_lib.FindActorByAnyName(tag);
	const CString name = (idx >= 0) ? m_lib.actors[idx].name : tag;
	if (!CVideoLibrary::SetRole(v, name, role))
		return;
	v.pending = false;   // 정보를 넣었으면 정식 등록 (임시 항목은 역할을 저장하지 않음)
	m_lib.SyncPartGroup(static_cast<size_t>(m_curItem));   // 분할 파일도 같은 역할
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
	m_actorChips.SetTags(SortActorsByRole(m_actorChips.Tags()));   // 칩 색 · 순서
}

void CRuliTissueDlg::OnActorChipMenu(int index, CPoint screenPt)
{
	if (m_curItem < 0 || index < 0 || index >= static_cast<int>(m_actorChips.Tags().size()))
		return;
	const CString tag = m_actorChips.Tags()[index];
	const int idx = m_lib.FindActorByAnyName(tag);

	CMenu menu;
	menu.CreatePopupMenu();
	// [역할 ▸] 알 수 없음 / 주연 / 조연 / 단역 / 카메오 (지금 역할에 체크) - 등록 안 된 배우도
	enum { M_ROLE = 2000 };
	CMenu roleMenu;
	roleMenu.CreatePopupMenu();
	const int curRole = ActorChipRole(tag);
	static const wchar_t* const kRoleNames[] = { L"알 수 없음", L"주연", L"조연", L"단역", L"카메오" };
	for (int r = CVideoLibrary::ROLE_UNKNOWN; r <= CVideoLibrary::ROLE_LAST; ++r)
	{
		roleMenu.AppendMenu(MF_STRING | (curRole == r ? MF_CHECKED : 0), M_ROLE + r, kRoleNames[r]);
		// 왼쪽 색 칸 = 칩 배경색 (알 수 없음 = 지금 칩 색)
		const COLORREF c = RoleChipColor(r);
		DarkMenu::SetItemColor(M_ROLE + r, c != CLR_INVALID ? c : TCOL(TC_LIGHT));
	}
	menu.AppendMenu(MF_POPUP | (IsItemOffline(m_curItem) ? MF_GRAYED : 0), reinterpret_cast<UINT_PTR>(roleMenu.GetSafeHmenu()), L"역할");
	menu.AppendMenu(MF_SEPARATOR);
	// 메뉴에는 별칭만 (대표 이름은 고르지 않음, 체크된 별칭을 다시 고르면 해제 → 대표 이름 표시)
	std::vector<CString> names;
	if (idx >= 0)
		for (const CString& al : CVideoLibrary::SplitList(m_lib.actors[idx].aliases))
			if (al.CompareNoCase(m_lib.actors[idx].name) != 0)
				names.push_back(al);
	const CString current = ActorChipDisplay(tag);
	if (idx >= 0)
	{
		if (names.empty())
			menu.AppendMenu(MF_STRING | MF_GRAYED, 0, L"(등록된 별칭 없음)");
		for (size_t i = 0; i < names.size(); ++i)
			menu.AppendMenu(MF_STRING | (names[i].CompareNoCase(current) == 0 ? MF_CHECKED : 0), static_cast<UINT_PTR>(i + 1), names[i]);
		menu.AppendMenu(MF_SEPARATOR);
		menu.AppendMenu(MF_STRING, 1000, L"배우 관리에서 편집...");
	}
	else
		menu.AppendMenu(MF_STRING | MF_GRAYED, 0, L"(배우 목록에 없는 이름)");
	const UINT cmd = DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY, screenPt.x, screenPt.y, this);
	if (cmd == 0)
		return;
	if (static_cast<int>(cmd) >= M_ROLE && static_cast<int>(cmd) <= M_ROLE + CVideoLibrary::ROLE_LAST)
	{
		SetActorChipRole(tag, static_cast<int>(cmd) - M_ROLE);
		return;
	}
	if (idx < 0)
		return;
	const ActorInfo& a = m_lib.actors[idx];
	if (cmd == 1000)
	{
		OpenActorManager(a.name);
		return;
	}
	if (cmd > names.size())
		return;
	CString chosen = names[cmd - 1];
	if (chosen.CompareNoCase(current) == 0)
		chosen = a.name;   // 체크된 별칭을 다시 고르면 해제 (대표 이름으로 표시)

	// 이 작품의 별칭: 이 배우 것은 고른 별칭으로 교체 (해제하면 별칭 없음)
	CString credited;
	m_editVAliases.GetWindowText(credited);
	std::vector<CString> list;
	for (const CString& al : CVideoLibrary::SplitList(credited))
		if (m_lib.FindActorByAnyName(al) != idx)
			list.push_back(al);
	if (chosen.CompareNoCase(a.name) != 0)
		list.push_back(chosen);
	// 다음에 이 배우를 넣을 때 초기값으로 쓸 별칭 (해제하면 대표 이름)
	m_lib.actors[idx].lastAlias = (chosen.CompareNoCase(a.name) != 0) ? chosen : CString();

	// 칩이 별칭으로 적혀 있으면 배우 대표 이름으로 정리
	CString actorsText;
	m_editActors.GetWindowText(actorsText);
	std::vector<CString> actors = CVideoLibrary::SplitList(actorsText);
	for (CString& n : actors)
		if (m_lib.FindActorByAnyName(n) == idx)
			n = a.name;

	m_editVAliases.SetWindowText(CVideoLibrary::JoinList(list));     // EN_CHANGE → 칩 갱신
	m_editActors.SetWindowText(CVideoLibrary::JoinList(CVideoLibrary::SplitList(CVideoLibrary::JoinList(actors))));
	OnDetailsChanged();
	CommitDetails();   // 바로 저장
}

void CRuliTissueDlg::OnEnChangeVAliases()
{
	// 참여 별칭이 바뀌면 배우 칩 표시(별칭)도 갱신
	if (m_actorChips.GetSafeHwnd())
		m_actorChips.SetTags(m_actorChips.Tags());
	OnDetailsChanged();
}

void CRuliTissueDlg::OnEnChangeActors()
{
	// 숨긴 배우 칸이 바뀌면 (영상 선택, [선택...] 결과, 별칭 칸에서 추가, 저장 후 정리) 칩도 갱신
	if (!m_syncingActors)
	{
		CString text;
		m_editActors.GetWindowText(text);
		m_actorChips.SetTags(SortActorsByRole(CVideoLibrary::SplitList(text)));   // 주연 → 조연 → 알 수 없음
	}
	RefreshActorStrip();   // 태그 아래 배우 카드도 갱신
	OnDetailsChanged();
}

void CRuliTissueDlg::OnBnClickedPickVAliases()
{
	if (DarkMenu::ClosedByClickOn(GetDlgItem(IDC_BTN_PICKVALIASES)->GetSafeHwnd()))
		return;   // 열린 메뉴를 이 버튼으로 닫았음 - 다시 열지 않음
	if (m_curItem < 0 || IsItemOffline(m_curItem))
		return;

	CString actorsText, current;
	m_editActors.GetWindowText(actorsText);
	m_editVAliases.GetWindowText(current);
	std::vector<CString> chosen = CVideoLibrary::SplitList(current);

	// 이 영상 배우들의 별칭 목록 (메뉴: "별칭   (배우)")
	struct Entry { CString alias; CString actor; };
	std::vector<Entry> entries;
	for (const CString& n : CVideoLibrary::SplitList(actorsText))
	{
		const int idx = m_lib.FindActorByAnyName(n);
		if (idx < 0)
			continue;
		for (const CString& al : CVideoLibrary::SplitList(m_lib.actors[idx].aliases))
			entries.push_back({ al, m_lib.actors[idx].name });
	}

	auto isChosen = [&](const CString& s)
	{
		for (const CString& c : chosen)
			if (c.CompareNoCase(s) == 0) return true;
		return false;
	};

	CMenu menu;
	menu.CreatePopupMenu();
	if (entries.empty())
	{
		menu.AppendMenu(MF_STRING | MF_GRAYED, 0,
			actorsText.IsEmpty() ? L"(먼저 배우를 지정하세요)" : L"(지정된 배우에 등록된 별칭이 없습니다 - 배우 관리에서 추가)");
	}
	else
	{
		for (size_t i = 0; i < entries.size(); ++i)
		{
			CString label = entries[i].alias + L"\t" + entries[i].actor;
			menu.AppendMenu(MF_STRING | (isChosen(entries[i].alias) ? MF_CHECKED : 0),
				static_cast<UINT_PTR>(i + 1), label);
		}
	}
	if (!chosen.empty())
	{
		menu.AppendMenu(MF_SEPARATOR);
		menu.AppendMenu(MF_STRING, 9999, L"모두 지우기");
	}

	CRect rc;
	GetDlgItem(IDC_BTN_PICKVALIASES)->GetWindowRect(&rc);
	const UINT cmd = DarkMenu::Track(menu, TPM_RIGHTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY,
		rc.right, rc.bottom, this);
	if (cmd == 0)
		return;

	if (cmd == 9999)
	{
		chosen.clear();
	}
	else if (cmd <= entries.size())
	{
		const CString& al = entries[cmd - 1].alias;
		if (isChosen(al))
			chosen.erase(std::remove_if(chosen.begin(), chosen.end(),
				[&](const CString& c) { return c.CompareNoCase(al) == 0; }), chosen.end());
		else
			chosen.push_back(al);
	}

	const CString result = CVideoLibrary::JoinList(chosen);
	if (result != current)
	{
		m_editVAliases.SetWindowText(result);
		OnDetailsChanged();
		CommitDetails();   // 저장
	}
}

void CRuliTissueDlg::OnBnClickedPickActors()
{
	if (m_curItem < 0 || IsItemOffline(m_curItem))
		return;

	CString current;
	m_editActors.GetWindowText(current);

	CActorPickDlg dlg(m_lib, current, this);
	if (dlg.DoModal() != IDOK)
	{
		if (dlg.m_added)   // 취소했어도 새로 만든 배우는 유지
		{
			m_lib.Save();
			MarkCategoriesDirty();
		}
		return;
	}

	if (dlg.m_result != current)
	{
		m_editActors.SetWindowText(dlg.m_result);
		ApplyDefaultAliases(current, dlg.m_result);
		OnDetailsChanged();
		CommitDetails();   // 저장 + 분류 갱신
	}
	else if (dlg.m_added)
	{
		m_lib.Save();
		MarkCategoriesDirty();
	}
}

int CRuliTissueDlg::SelectedActorIndex() const
{
	if (m_actorSel < 0 || m_actorSel >= static_cast<int>(m_actorRows.size()))
		return -1;
	return m_actorRows[m_actorSel];
}

void CRuliTissueDlg::RebuildActorGrid()
{
	CString query;
	m_editSearch.GetWindowText(query);
	query.Trim();
	query.MakeLower();

	// 출연작 수
	m_actorCounts.clear();
	m_actorBytes.clear();
	const std::map<CString, int> nameIndex = m_lib.ActorNameIndex();
	BuildMergeKeys();
	std::set<CString> seenWork;   // 분할 영상 합쳐 보기: 같은 묶음 파트는 배우마다 1편 (용량은 모두 더함)
	for (const VideoItem& v : m_lib.items)
	{
		std::set<CString> seen;   // 이름과 별칭이 함께 적혀 있어도 한 편으로
		for (const CString& n : CVideoLibrary::SplitList(v.actors))
		{
			const CString key = m_lib.ActorKeyOf(nameIndex, n);   // 별칭 → 배우 이름
			if (seen.insert(key).second)
			{
				if (CountOnce(seenWork, static_cast<int>(&v - m_lib.items.data()), key))
					++m_actorCounts[key];
				m_actorBytes[key] += v.size;   // 트리맵 [용량] 기준
			}
		}
	}


	m_actorRows.clear();
	for (size_t i = 0; i < m_lib.actors.size(); ++i)
	{
		const ActorInfo& a = m_lib.actors[i];
		if (m_actorGender == 1 && a.gender != L"여성")
			continue;   // 성별 거르기: 여성만
		if (m_actorGender == 2 && a.gender != L"남성")
			continue;   // 남성만
		if (!query.IsEmpty())
		{
			CString hay = a.name + L"\n" + a.aliases;
			hay.MakeLower();
			if (hay.Find(query) < 0)
				continue;
		}
		m_actorRows.push_back(static_cast<int>(i));
	}
	auto countOf = [this](const ActorInfo& a) -> int
	{
		CString key = a.name;
		key.MakeLower();
		auto it = m_actorCounts.find(key);
		return (it != m_actorCounts.end()) ? it->second : 0;
	};
	std::sort(m_actorRows.begin(), m_actorRows.end(), [this, &countOf](int a, int b)
	{
		// 즐겨찾기한 배우를 먼저, 그 안에서는 정렬 콤보 기준 (이름 / 작품수, 같으면 이름 순)
		const ActorInfo& x = m_lib.actors[a];
		const ActorInfo& y = m_lib.actors[b];
		if (x.favorite != y.favorite)
			return x.favorite;
		if (m_actorSortCol == 1)
		{
			const int cx = countOf(x), cy = countOf(y);
			if (cx != cy)
				return m_actorSortAsc ? (cx < cy) : (cx > cy);
			return ::StrCmpLogicalW(x.name, y.name) < 0;
		}
		const int c = ::StrCmpLogicalW(x.name, y.name);
		return m_actorSortAsc ? (c < 0) : (c > 0);
	});

	// 페이지 나누기: 지금 페이지의 배우만 (m_actorRows = 그 페이지)
	m_totalActor = static_cast<int>(m_actorRows.size());
	{
		int first = 0, last = 0;
		SlicePage(m_pageActor, m_totalActor, first, last);
		if (m_actorView == 1)
			first = 0, last = m_totalActor;   // [트리맵]: 페이지 나누기 없이 전체 (출연작 화면에 있어도 - 돌아오면 바로 차트)
		if (first > 0 || last < m_totalActor)
			m_actorRows = std::vector<int>(m_actorRows.begin() + first, m_actorRows.begin() + last);
	}

	// 이전 선택 복원
	m_actorSel = -1;
	for (size_t row = 0; row < m_actorRows.size(); ++row)
	{
		if (m_lib.actors[m_actorRows[row]].name.CompareNoCase(m_actorSelName) == 0)
		{
			m_actorSel = static_cast<int>(row);
			break;
		}
	}

	m_actorGrid.Refresh();
	if (m_actorSel >= 0)
		m_actorGrid.OnSelectionChanged();
	RebuildTreemap();
	if (IsActorGridMode() || IsCategoryListMode())
		UpdateStatus();
	if (IsActorGridMode())
		UpdatePager();
	RefreshActorStrip();   // 배우 정보(사진·별점·즐겨찾기)가 바뀌었을 수 있음
}

int CRuliTissueDlg::GetActorThumbIndex(int actorIdx)
{
	if (actorIdx < 0 || actorIdx >= static_cast<int>(m_lib.actors.size()))
		return 0;
	const ActorInfo& a = m_lib.actors[actorIdx];
	if (a.photo.IsEmpty())
		return 0;

	CString key = L"actor:" + a.name + L"|" + a.photo;
	key.MakeLower();
	auto it = m_thumbIndex.find(key);
	if (it != m_thumbIndex.end())
		return it->second;

	int image = 0;
	CImage src;
	if (::PathFileExistsW(a.photo) && LoadImageFileSfw(src, a.photo))   // SFW: 모자이크
		image = AddThumbnail(&src, nullptr);
	m_thumbIndex[key] = image;
	return image;
}

void CRuliTissueDlg::SelectActorRow(int row)
{
	if (row < 0 || row >= static_cast<int>(m_actorRows.size()))
		return;
	m_actorSel = row;
	m_actorSelName = m_lib.actors[m_actorRows[row]].name;
	m_actorGrid.OnSelectionChanged();
	if (m_treemap.GetSafeHwnd())
		m_treemap.SetSelectedTag(row);
	ShowActorInfo(m_actorRows[row]);
}

void CRuliTissueDlg::ShowActorInfo(int actorIdx)
{
	// 오른쪽 패널: 배우 사진과 정보 (동영상 편집 칸은 비활성)
	SetNameRich(false);
	CommitDetails();
	ShowDetails(-1);
	const bool validActor = (actorIdx >= 0 && actorIdx < static_cast<int>(m_lib.actors.size()));
	m_actorInfoIdx = validActor ? actorIdx : -1;
	UpdateActorStudioStrip(m_actorInfoIdx);   // 하단 제작사 / 레이블 카드
	if (!validActor)
	{
		m_staticName.SetWindowText(L"(선택된 배우 없음)");
		UpdateActorPanel(nullptr, 0);
		m_preview.SetPlaceholder(L"배우를 선택하세요.");
		return;
	}

	const ActorInfo& a = m_lib.actors[actorIdx];
	CString key = a.name;
	key.MakeLower();
	auto it = m_actorCounts.find(key);
	const int count = (it != m_actorCounts.end()) ? it->second : 0;

	const int age = CVideoLibrary::CalcAge(a.birth);
	CString title = L"배우: " + a.name;
	if (age >= 0)
	{
		CString t;
		t.Format(L"  (만 %d세)", age);
		title += t;
	}
	m_staticName.SetWindowText(title);
	UpdateActorPanel(&a, count);   // 오른쪽 아래 배우 상세

	// 생년월일 · 국적 · 키 · 데뷔일 · 출연 수 · 별칭
	std::vector<CString> parts;
	if (!a.birth.IsEmpty())       parts.push_back(L"생년월일 " + a.birth);
	if (!a.gender.IsEmpty())      parts.push_back(a.gender);
	if (!a.nationality.IsEmpty()) parts.push_back(a.nationality);
	if (!a.height.IsEmpty())      parts.push_back(a.height + L"cm");
	if (!a.debut.IsEmpty())       parts.push_back(L"데뷔 " + a.debut);
	if (!a.retire.IsEmpty())      parts.push_back(L"은퇴 " + a.retire);
	CString cnt;
	cnt.Format(L"출연 %d편", count);
	parts.push_back(cnt);
	if (!a.aliases.IsEmpty())     parts.push_back(L"별칭: " + a.aliases);
	CString info;
	for (const CString& p : parts)
	{
		if (!info.IsEmpty()) info += L" · ";
		info += p;
	}
	m_staticImage.SetWindowText(info);

	m_preview.Clear();
	if (a.photo.IsEmpty() || !::PathFileExistsW(a.photo) || !m_preview.SetImageFile(a.photo, true))
	{
		// 사진 없음: 배우 카드와 같은 기본 이미지 (성별 실루엣, 가운데 3:4 칸)
		const ActorInfo copy = a;
		m_preview.SetDefaultImage([copy](CDC* dc, const CRect& rc)
		{
			int h = rc.Height(), w = h * 3 / 4;
			if (w > rc.Width()) { w = rc.Width(); h = w * 4 / 3; }
			const CRect box(rc.left + (rc.Width() - w) / 2, rc.top + (rc.Height() - h) / 2,
				rc.left + (rc.Width() - w) / 2 + w, rc.top + (rc.Height() - h) / 2 + h);
			dc->FillSolidRect(box, kThumbBackColor);
			DrawDefaultActorImage(dc, box, copy);
		});
	}
}

void CRuliTissueDlg::DrillIntoActor(int row)
{
	if (row < 0 || row >= static_cast<int>(m_actorRows.size()))
		return;
	const ActorInfo& a = m_lib.actors[m_actorRows[row]];

	CommitDetails();
	m_actorSel = row;
	m_actorSelName = a.name;
	m_drill = a.name;
	m_pageDrill = 0;   // 출연작은 첫 페이지부터
	EnterActorDrillFilters();   // 출연작 화면의 정렬 · 별점 · 페이지당 개수 (따로 저장한 값)
	// 확대 단계도 출연작 화면 값으로 (배우 격자와 따로)
	m_zoomSlider.SetPos(m_zoom[ZoomSlot()]);
	SetupActorCards();
	m_catKind = CAT_VALUE;
	m_catValue = a.name;

	// 배우 검색어는 보관하고, 출연작은 검색어 없이 전부 표시
	m_editSearch.GetWindowText(m_savedSearch);
	m_editSearch.SetWindowText(L"");   // EN_CHANGE → ApplyFilter

	CString key = a.name;
	key.MakeLower();
	auto it = m_actorCounts.find(key);
	CString title;
	title.Format(L"배우: %s  (출연 %d편)", static_cast<LPCWSTR>(a.name),
		it != m_actorCounts.end() ? it->second : 0);
	SetDlgItemText(IDC_STATIC_ACTOR_TITLE, title);
	SetDlgItemText(IDC_BTN_ACTOR_BACK, L"◀ 배우 목록");
	m_drillActorIdx = m_actorRows[row];
	UpdateDrillHeader();   // 위쪽 배우 사진 + 정보

	ShowDetails(-1);
	UpdateLeftPane();
	ApplyFilter();
	m_grid.ScrollToTop();   // 카드로 들어가면 출연작은 맨 위부터
	m_grid.SetFocus();
}

void CRuliTissueDlg::EnterActorDrillFilters(int ctx)
{
	if (m_drillFilters)
		return;
	m_drillCtx = (ctx == 2) ? 2 : 1;
	// 영상 탭 값 보관
	m_mainSortCol = m_sortColumn;
	m_mainSortAsc = m_sortAsc;
	m_mainRating = (std::max)(0, m_comboFilter.GetCurSel());
	// 출연작 화면 값 (처음이면 영상 탭 값으로 시작)
	CWinApp* app = AfxGetApp();
	int col = app->GetProfileInt(L"Settings", DrillKey(L"SortColumn"), m_sortColumn);
	if (col < COL_NAME || col > SORT_LAST)
		col = m_sortColumn;
	m_sortColumn = col;
	m_sortAsc = app->GetProfileInt(L"Settings", DrillKey(L"SortAsc"), m_sortAsc ? 1 : 0) != 0;
	int rating = app->GetProfileInt(L"Settings", DrillKey(L"Rating"), 0);
	if (rating < 0 || rating >= m_comboFilter.GetCount())
		rating = 0;
	m_comboFilter.SetCurSel(rating);
	m_drillFilters = true;
	ApplyTabPageSize();
	UpdateSortArrows();
	UpdateSortUI();
}

void CRuliTissueDlg::LeaveActorDrillFilters()
{
	if (!m_drillFilters)
		return;
	// 출연작 화면 값 저장 (정렬 · 페이지당 개수는 바꿀 때 이미 저장)
	AfxGetApp()->WriteProfileInt(L"Settings", DrillKey(L"Rating"), (std::max)(0, m_comboFilter.GetCurSel()));
	m_drillFilters = false;
	// 영상 탭 값 되돌림
	m_sortColumn = m_mainSortCol;
	m_sortAsc = m_mainSortAsc;
	m_comboFilter.SetCurSel(m_mainRating);
	ApplyTabPageSize();
	UpdateSortArrows();
	UpdateSortUI();
}

void CRuliTissueDlg::UpdateDrillHeader()
{
	if (!m_drillPanel.GetSafeHwnd())
		return;
	const bool valid = (m_drillActorIdx >= 0 && m_drillActorIdx < static_cast<int>(m_lib.actors.size()));
	if (!valid)
	{
		m_drillPanel.SetActor(nullptr, 0);
		m_drillPhoto.Clear();
		return;
	}
	const ActorInfo& a = m_lib.actors[m_drillActorIdx];
	CString key = a.name;
	key.MakeLower();
	auto it = m_actorCounts.find(key);
	const int count = (it != m_actorCounts.end()) ? it->second : 0;
	m_drillPanel.SetActor(&a, count, m_lib.FindCodeOnDate(a.name, a.debut));
	if (a.photo.IsEmpty() || !::PathFileExistsW(a.photo) || !m_drillPhoto.SetImageFile(a.photo, true))
	{
		// 사진 없음: 배우 카드와 같은 기본 이미지 (성별 실루엣)
		const ActorInfo copy = a;
		m_drillPhoto.SetDefaultImage([copy](CDC* dc, const CRect& rc)
		{
			dc->FillSolidRect(rc, kThumbBackColor);
			DrawDefaultActorImage(dc, rc, copy);
		});
	}
}

void CRuliTissueDlg::OnBnClickedActorBack()
{
	BackToList();
}

void CRuliTissueDlg::OnActorShowVideos()
{
	if (IsActorGridMode())
	{
		if (m_actorSel >= 0)
			DrillIntoActor(m_actorSel);
	}
	else if (IsCategoryListMode())
	{
		DrillIntoCategory(m_listCat.GetNextItem(-1, LVNI_SELECTED));
	}
}

void CRuliTissueDlg::OnActorEdit()
{
	if (m_mode == MODE_ACTOR)
	{
		const int idx = SelectedActorIndex();
		OpenActorManager(idx >= 0 ? m_lib.actors[idx].name : CString());
	}
	else if (m_mode == MODE_STUDIO)
	{
		OnManageStudios();
	}
	else if (m_mode == MODE_TAG)
	{
		OnManageTags();
	}
	else if (m_mode == MODE_COLLECTION)
	{
		RenameSelectedCollection();   // 컬렉션: F2 = 편집 (제목 · 커버 · 메모)
	}
}

bool CRuliTissueDlg::ActorGridOwner::GridDrawCard(CDC* dc, int row, const CRect& card, bool selected, bool focused)
{
	dlg->DrawActorCard(dc, row, card, selected, focused);
	return true;
}

bool CRuliTissueDlg::ActorGridOwner::GridClick(int row, const CRect& card, CPoint pt)
{
	if (row < 0 || row >= static_cast<int>(dlg->m_actorRows.size()))
		return false;
	const int part = GridHitPart(row, card, pt);
	if (part == 2)
	{
		dlg->ToggleActorCheck(dlg->m_actorRows[row]);
		return true;
	}
	if (part != 1)
		return false;
	dlg->ToggleActorFavorite(dlg->m_actorRows[row]);
	return true;
}

bool CRuliTissueDlg::ActorGridOwner::GridDblClick(int row, const CRect& card, CPoint pt)
{
	// 체크 칸을 빠르게 두 번 누름: 두 번째 클릭도 체크 전환 (출연작 화면으로 들어가지 않음)
	if (row < 0 || row >= static_cast<int>(dlg->m_actorRows.size()) || GridHitPart(row, card, pt) != 2)
		return false;
	dlg->ToggleActorCheck(dlg->m_actorRows[row]);
	return true;
}

bool CRuliTissueDlg::IsActorChecked(int actorIdx) const
{
	if (actorIdx < 0 || actorIdx >= static_cast<int>(m_lib.actors.size()) || m_actorChecked.empty())
		return false;
	CString key = m_lib.actors[actorIdx].name;
	key.MakeLower();
	return m_actorChecked.count(key) > 0;
}

void CRuliTissueDlg::ToggleActorCheck(int actorIdx)
{
	if (actorIdx < 0 || actorIdx >= static_cast<int>(m_lib.actors.size()))
		return;
	CString key = m_lib.actors[actorIdx].name;
	key.MakeLower();
	if (!m_actorChecked.erase(key))
		m_actorChecked.insert(key);
	for (size_t row = 0; row < m_actorRows.size(); ++row)
	{
		CRect r;
		if (m_actorRows[row] == actorIdx && m_actorGrid.GetTileRect(static_cast<int>(row), r))
			m_actorGrid.InvalidateRect(&r, FALSE);
	}
}

std::vector<int> CRuliTissueDlg::CheckedActorIndices() const
{
	std::vector<int> out;
	for (size_t i = 0; i < m_lib.actors.size() && !m_actorChecked.empty(); ++i)
		if (IsActorChecked(static_cast<int>(i)))
			out.push_back(static_cast<int>(i));
	return out;
}

void CRuliTissueDlg::ToggleActorFavorite(int actorIdx)
{
	if (actorIdx < 0 || actorIdx >= static_cast<int>(m_lib.actors.size()))
		return;
	ActorInfo& a = m_lib.actors[actorIdx];
	a.favorite = !a.favorite;
	m_lib.Save();
	m_actorSelName = a.name;
	RebuildActorGrid();          // 즐겨찾기가 앞으로 오도록 다시 정렬 (선택은 이름으로 유지)
	ShowActorInfo(actorIdx);     // 오른쪽 패널 하트
}

void CRuliTissueDlg::UpdateActorPanel(const ActorInfo* a, int count)
{
	if (!m_actorPanel.GetSafeHwnd())
		return;
	const int before = m_actorPanel.CalcHeight(0);   // 0 = 패널의 지금 폭 기준
	// 데뷔일과 같은 날 발매된 출연작이 있으면 그 품번을 데뷔일 오른쪽에
	const CString debutCode = a ? m_lib.FindCodeOnDate(a->name, a->debut) : CString();
	m_actorPanel.SetStorage(a ? ActorStorageText(a->name) : CString());   // 저장 위치 (여러 드라이브에 흩어졌는지)
	m_actorPanel.SetActor(a, count, debutCode);
	// 줄 수가 바뀌어 필요한 높이가 달라지면 미리보기/패널 배치 다시
	if (m_layoutReady && m_actorPanel.CalcHeight(0) != before)
	{
		CRect client;
		GetClientRect(&client);
		LayoutControls(client.Width(), client.Height());   // 옮긴 영역은 LayoutControls 가 다시 그림
	}
}

int CRuliTissueDlg::ActorGridOwner::GridHitPart(int /*row*/, const CRect& card, CPoint pt)
{
	if (CheckKeyDown())
		return 2;   // Ctrl + 클릭 = 카드 어디를 눌러도 체크
	CRect heart = dlg->ActorHeartRect(card);
	heart.InflateRect(3, 3);   // 조금 넉넉하게
	if (heart.PtInRect(pt))
		return 1;
	CRect check = dlg->ActorCheckRect(card);
	check.InflateRect(3, 3);
	return check.PtInRect(pt) ? 2 : 0;
}

CRect CRuliTissueDlg::ActorCheckRect(const CRect& card) const
{
	const int size = m_checkSize;   // 고정 크기 (예전: 카드 폭의 12% → 탭 · 확대 단계마다 달랐음)
	const int pad = (std::max)(4, m_cardPad * 2 / 3);
	return CRect(card.left + pad, card.top + pad, card.left + pad + size, card.top + pad + size);
}

CRect CRuliTissueDlg::ActorHeartRect(const CRect& card) const
{
	const int size = (std::max)(16, card.Width() * 15 / 100);
	const int pad = (std::max)(4, m_cardPad * 2 / 3);
	return CRect(card.right - pad - size, card.top + pad, card.right - pad, card.top + pad + size);
}

bool CRuliTissueDlg::ActorChipGender(const CString& tag, CString& sym, COLORREF& col)
{
	const int idx = m_lib.FindActorByAnyName(tag);
	if (idx < 0 || idx >= static_cast<int>(m_lib.actors.size()))
		return false;
	return GenderSymbol(m_lib.actors[idx].gender, sym, col);
}

void CRuliTissueDlg::SetupActorCards()
{
	// 글꼴: 이름은 조금 크게 굵게, 성별 기호는 기호 글꼴
	LOGFONT lf = {};
	if (CFont* f = GetFont())
		f->GetLogFont(&lf);
	LOGFONT nameLf = lf;
	nameLf.lfHeight = lf.lfHeight * 115 / 100;
	nameLf.lfWeight = FW_BOLD;
	m_cardNameFont.DeleteObject();
	m_cardNameFont.CreateFontIndirect(&nameLf);
	LOGFONT symLf = lf;
	symLf.lfHeight = lf.lfHeight * 150 / 100;
	symLf.lfWeight = FW_BOLD;
	symLf.lfCharSet = DEFAULT_CHARSET;
	wcscpy_s(symLf.lfFaceName, L"Segoe UI Symbol");
	m_cardSymbolFont.DeleteObject();
	m_cardSymbolFont.CreateFontIndirect(&symLf);
	LOGFONT actorSymLf = symLf;   // 배우 탭 카드 성별 기호: 2pt 크게
	actorSymLf.lfHeight = symLf.lfHeight + lf.lfHeight * 2 / 9;
	if (actorSymLf.lfHeight == symLf.lfHeight)
		actorSymLf.lfHeight += (symLf.lfHeight < 0) ? -2 : 2;
	m_actorSymbolFont.DeleteObject();
	m_actorSymbolFont.CreateFontIndirect(&actorSymLf);
	LOGFONT videoLf = nameLf;   // 영상 카드 제목: 카드 이름 글꼴보다 2pt 크게
	videoLf.lfHeight = nameLf.lfHeight + lf.lfHeight * 2 / 9;
	if (videoLf.lfHeight == nameLf.lfHeight)
		videoLf.lfHeight += (nameLf.lfHeight < 0) ? -2 : 2;
	m_videoTitleFont.DeleteObject();
	m_videoTitleFont.CreateFontIndirect(&videoLf);
	LOGFONT actorLf = nameLf;   // 배우 카드 이름(첫 줄): 카드 제목 글꼴보다 3pt 크게 (1pt + 2pt)
	actorLf.lfHeight = nameLf.lfHeight + lf.lfHeight * 3 / 9;
	if (actorLf.lfHeight == nameLf.lfHeight)
		actorLf.lfHeight += (nameLf.lfHeight < 0) ? -3 : 3;
	m_actorNameFont.DeleteObject();
	m_actorNameFont.CreateFontIndirect(&actorLf);
	LOGFONT subLf = lf;   // 기본(9pt)보다 1pt 크게 (영상 카드 발매일 · 메모 기준)
	subLf.lfHeight = lf.lfHeight * 10 / 9;
	if (subLf.lfHeight == lf.lfHeight)
		subLf.lfHeight += (lf.lfHeight < 0) ? -1 : 1;
	LOGFONT cardSubLf = lf;   // 배우 카드 괄호 안 이름(둘째·셋째 줄): 기본(9pt)보다 2pt 크게
	cardSubLf.lfHeight = lf.lfHeight * 11 / 9;
	if (cardSubLf.lfHeight == subLf.lfHeight)
		cardSubLf.lfHeight += (lf.lfHeight < 0) ? -1 : 1;
	m_cardSubFont.DeleteObject();
	m_cardSubFont.CreateFontIndirect(&cardSubLf);
	LOGFONT vsubLf = subLf;   // 영상 카드 발매일 · 메모: 1pt 큰 크기 + 굵게
	vsubLf.lfWeight = FW_BOLD;
	m_vcardSubFont.DeleteObject();
	m_vcardSubFont.CreateFontIndirect(&vsubLf);

	CClientDC dc(this);
	TEXTMETRIC tm = {};
	CFont* old = dc.SelectObject(&m_cardNameFont);
	dc.GetTextMetrics(&tm);
	m_cardLineB = tm.tmHeight + 1;
	dc.SelectObject(GetFont());
	dc.GetTextMetrics(&tm);
	m_cardLine = tm.tmHeight + 1;
	dc.SelectObject(&m_cardSubFont);
	dc.GetTextMetrics(&tm);
	m_cardSubLine = tm.tmHeight + 1;
	dc.SelectObject(&m_vcardSubFont);
	dc.GetTextMetrics(&tm);
	m_vcardSubLine = tm.tmHeight + 1;
	dc.SelectObject(&m_actorNameFont);
	dc.GetTextMetrics(&tm);
	m_actorLineB = tm.tmHeight + 1;
	dc.SelectObject(&m_videoTitleFont);
	dc.GetTextMetrics(&tm);
	m_videoLineB = tm.tmHeight + 1;
	m_vcardMemoGap = ::MulDiv(2, dc.GetDeviceCaps(LOGPIXELSY), 72);   // 2pt → 픽셀
	dc.SelectObject(old);

	m_cardPad = DX(5);
	m_checkSize = (std::max)(14, DY(10));   // 카드 체크 칸: 모든 탭 · 확대 단계에서 같은 크기 (기본 글꼴 높이의 약 1.25배, DPI 반영)
	const int oldCardW = m_cardW, oldVcardW = m_vcardW;   // 크기가 바뀔 때만 이미지 캐시를 비움
	const double zoom = ZoomFactor();   // 탭별 확대 단계
	m_cardW = static_cast<int>(DX(108) * zoom);
	m_cardImgH = m_cardW * 3 / 2;   // 세로 사진 2:3
	m_actorNameGap = (std::max)(0, m_cardPad - m_vcardMemoGap);   // 사진 ~ 이름 간격: 기본 여백보다 2pt 좁게
	m_cardH = m_cardImgH
		+ m_actorNameGap + (std::max)(m_actorLineB * 2, m_actorLineB + m_cardSubLine * 2)   // 성별 + 이름 (굵은 1줄 + 괄호 안 이름 2줄 자리)
		+ m_cardLine + m_cardPad / 2           // 나이
		+ 1                                    // 구분선
		+ m_cardPad + m_cardLine + m_cardPad;  // ▶ 출연 수 · 스튜디오 수
	m_actorGrid.SetFixedTile(m_cardW, m_cardH);

	// 영상 상세 정보의 출연 배우 카드 (확대 단계와 상관없이 고정 크기, 사진 3:4)
	m_stripCardW = DX(78);   // 1.5배 (예전 DX(52))
	m_stripCardH = m_stripCardW * 4 / 3 + m_cardPad / 2 + m_cardLineB + m_cardLine * 2 + m_cardPad / 2   // 글자 3줄 (굵은 이름 + 2줄)
		+ 1 + m_cardPad / 2 + m_cardLine + m_cardPad / 2;                          // 구분선 + 제작 당시 나이
	m_stripCardCurH = StripShowsAge() ? m_stripCardH : m_stripCardH - StripAgeH();
	if (m_actorStrip.GetSafeHwnd())
		m_actorStrip.SetCardSize(m_stripCardW, m_stripCardCurH, DX(4));
	if (m_cardW != oldCardW)
		m_actorPortraits.clear();

	// 영상 카드: 가로 이미지(16:9) + 제목 + 발매일 + 메모 3줄 + 구분선 + 태그/배우 수
	//  영상 화면(영상 탭 · 배우 / 제작사 / 태그 / 컬렉션 영상): 해상도별 표의 "가로 몇 개"로 폭을 정함 (상세 화면 접힘 기준 - 펼치면 그만큼 덜 들어감)
	m_vcardW = static_cast<int>(DX(146) * zoom);
	int wallW = 0;   // [월 모드] 칸 폭
	if (VideoViewSlot() >= 0 && m_grid.GetSafeHwnd())
	{
		int monW = 0;
		const int refW = VideoRefGridWidth(&monW);   // 처음 계산한 값 그대로
		const int step = (std::max)(0, (std::min)(3, m_zoom[ZoomSlot()]));
		const int pad = m_grid.BasePad();
		if (refW > DX(200))
		{
			m_vcardW = (std::max)(DX(80), refW / VideoColumns(step, false, monW) - pad * 2);   // [격자]: 칸 = 카드 + 여백 × 2
			wallW = (std::max)(DX(60), refW / VideoColumns(step, true, monW));                // [월 모드]: 여백 없음
		}
	}
	m_vcardImgH = m_vcardW * 9 / 16;
	m_vcardH = m_vcardImgH
		+ m_cardPad + m_videoLineB + DX(2)     // 제목 (2pt 큰 글꼴)
		+ m_vcardSubLine + m_vcardMemoGap       // 발매일 / ● 임시 (1pt 큰 굵은 글꼴) + 메모와의 간격 2pt
		+ m_vcardSubLine * 3 + m_cardPad        // 메모 3줄 (1pt 큰 굵은 글꼴)
		+ 1                                     // 구분선
		+ m_cardPad + m_cardLine + m_cardPad;   // 태그 수 · 배우 수
	// 영상 탭 [세로] 격자: 배우 카드 폭, 세로 3:4, 이미지만
	m_pcardW = m_cardW;
	m_pcardH = m_pcardW * 4 / 3;
	m_grid.SetTilePad(VideoWallActive() ? 0 : (VideoLabelActive() ? DX(2) : -1));   // [월 모드]: 칸끼리 딱 붙임, [레이블]: 줄 사이 좁게
	if (!VideoLabelActive())
		m_grid.SetFillColumns(0, 1);
	if (VideoLabelActive())
	{
		// [레이블]: 줄 = 격자 폭 전체, 높이 = 세로 커버(3:4, 확대 단계 반영) + 위아래 여백 / 묶음 머리줄 = 제목 줄 + 열 이름 줄
		m_lrowCoverW = (std::max)(DX(61), static_cast<int>(DX(88) * zoom * 0.9));   // 2배 (예전 DX(44)) 에서 10% 줄임
		{
			// 품번 칸: 품번 글꼴로 10글자 (예: ABCDE-1234) + 조금 여유
			CClientDC cdc(this);
			CFont* of = cdc.SelectObject(m_lblCodeFont.GetSafeHandle() ? &m_lblCodeFont : GetFont());
			m_lcodeW = cdc.GetTextExtent(L"ABCDE-1234").cx + DX(6);
			m_lcodeLineH = cdc.GetTextExtent(L"A").cy + 2;   // 정보 칸 품번 줄
			cdc.SelectObject(m_lblFont.GetSafeHandle() ? &m_lblFont : GetFont());
			m_llineH = cdc.GetTextExtent(L"가A").cy + 1;      // 발매일 · 제목 줄
			cdc.SelectObject(of);
		}
		m_lrowCoverH = m_lrowCoverW * 4 / 3;
		m_lrowH = m_lrowCoverH + DX(5) * 2;
		m_lgroupH = DX(8) + m_videoLineB + DX(8);   // 제목 줄만 (열 이름 줄 없음)
		m_limgH = (std::max)(DX(36), static_cast<int>(DX(44) * zoom));   // 레이블 이미지 높이 (확대 단계 반영)
		m_grid.SetGroupHeaderHeight(m_lgroupH);
		m_grid.SetFixedTile(DX(300), m_lrowH);
		// 2열 배치: 카드 하나가 체크 · 커버 · 정보(최소) · 출연 배우(최소)가 들어가는 폭 이상이면 한 줄에 2개, 모자라면 1개
		const int minW = DX(8) * 4 + DX(2) + m_checkSize + m_lrowCoverW + (std::max)(m_lcodeW, DX(130)) + DX(90);
		m_grid.SetFillColumns(minW, 2);
	}
	else
		m_grid.SetGroupHeaderHeight(0);
	if (VideoLabelActive())
	{
		// 위에서 정함
	}
	else if (VideoPortraitActive())
		m_grid.SetFixedTile(m_pcardW, m_pcardH);
	else if (VideoWallActive())
	{
		// [월 모드]: 16:9 이미지만 - 해상도별 표의 "가로 몇 개" (표를 못 쓰면 [격자] 이미지 폭)
		const int ww = (wallW > 0) ? wallW : m_vcardW;
		m_grid.SetFixedTile(ww, ww * 9 / 16);
	}
	else
		m_grid.SetFixedTile(m_vcardW, m_vcardH);
	if (m_vcardW != oldVcardW)
		ClearVideoCovers();

	// 스튜디오 카드: 로고 영역(16:9, 안쪽 여백) + 이름 + 구분선 + 영상/배우 수
	// 태그 카드는 25% 작게, 제작사 · 레이블 카드는 30% 작게 (영상 카드 폭 기준 - 확대 단계마다 같은 비율), 컬렉션은 영상 카드 폭 (대표 영상 이미지)
	m_scardW = (m_mode == MODE_TAG) ? m_vcardW * 3 / 4 : (m_mode == MODE_STUDIO ? m_vcardW * 7 / 10 : m_vcardW);
	// 제작사 · 태그 카드 폭: 최소 확대 단계 폭이 기준(1.0), 단계마다 표의 배율을 곱함
	//  - 태그: 1.0 / 1.13 / 1.27 / 1.43 (단계 사이가 작음 - 글자 줄 높이는 그대로라 크게 늘리면 비율이 많이 달라짐)
	//  - 제작사: 1.0 / 1.37 / 1.89 / 2.6
	static const double kTagStep[4] = { 1.0, 1.129, 1.271, 1.429 };
	static const double kStudioStep[4] = { 1.0, 1.374, 1.888, 2.597 };
	const int step = (std::max)(0, (std::min)(3, m_zoom[ZoomSlot()]));
	if (m_mode == MODE_TAG || m_mode == MODE_STUDIO)
	{
		// 최소 단계 기준 폭
		//  - 제작사: DX(146) × 2.1 × 0.70 × 0.70 × 0.55 (최대 단계 = 그 2.6배)
		//  - 태그: DX(146) × 2.1 × 0.75 × 0.70 (줄이기 전 폭 - 아래 tagSize 에서 60% 로 줄임)
		if (m_mode == MODE_STUDIO)
			m_scardW = static_cast<int>(DX(146) * 2.1 * 0.70 * 0.70 * 0.55 * kStudioStep[step] + 0.5);
		else
			m_scardW = static_cast<int>(DX(146) * 2.1 * 0.75 * 0.70 * kTagStep[step] + 0.5);
	}
	const int textH = m_cardPad + m_cardLineB + m_cardPad / 2          // 이름
		+ 1                                                             // 구분선
		+ m_cardPad + m_cardLine + m_cardPad;                           // ▶ 영상 수 · 배우 수
	m_scardLogoH = (m_scardW - m_cardPad * 2) * 9 / 16;                 // 로고 영역 (16:9)
	m_scardH = m_cardPad * 2 + m_scardLogoH + textH;
	if (m_mode == MODE_TAG)
	{
		// 태그 카드: 가로 · 세로 원래의 60% (50% 축소 → 20% 키움, 글자 줄 높이는 그대로라 꼬리표 아이콘 칸을 줄여 높이를 맞춤, 아이콘 칸은 최소 DX(14))
		auto tagSize = [&](double stepK, int& w, int& h, int& logo)
		{
			const int fw = static_cast<int>(DX(146) * 2.1 * 0.75 * 0.70 * stepK);      // 줄이기 전 폭 (stepK = 최소 단계 기준 배율)
			const int fh = m_cardPad * 2 + (fw - m_cardPad * 2) * 9 / 16 + textH;      // 줄이기 전 높이
			w = (std::max)(DX(60), fw * 6 / 10);
			logo = (std::max)(DX(14), fh * 6 / 10 - m_cardPad * 2 - textH);
			h = m_cardPad * 2 + logo + textH;
		};
		// 최소 단계 카드를 기준으로 만들고, 단계마다 가로 · 세로에 같은 배율을 곱함 → 모든 단계에서 가로:세로 비율이 같음
		//  - 기준(최소 단계): 폭 = 최소 단계 폭, 높이 = 글자 줄 + 아이콘 칸 - 가로:세로는 예전 최대 단계 카드의 비율
		//  - 글자 크기는 단계와 상관없이 그대로라 늘어난 높이는 꼬리표 아이콘 칸이 가져감
		int w0 = 0, h0 = 0, logo0 = 0, wMax = 0, hMax = 0, logoMax = 0;
		tagSize(kTagStep[0], w0, h0, logo0);
		tagSize(kTagStep[3], wMax, hMax, logoMax);
		if (hMax > 0)
			w0 = (std::max)(w0, MulDiv(h0, wMax, hMax));
		const double k = kTagStep[step];   // 1.0 ~ 1.43
		m_scardW = static_cast<int>(w0 * k + 0.5);
		m_scardH = static_cast<int>(h0 * k + 0.5);
		m_scardLogoH = (std::max)(DX(14), m_scardH - m_cardPad * 2 - textH);
		m_scardH = m_cardPad * 2 + m_scardLogoH + textH;
	}
	// 제작사 · 레이블 카드: 글자 크기 · 여백은 확대 단계와 상관없이 그대로, 로고 칸은 늘 카드 폭의 16:9 (로고가 차지하는 비율이 단계마다 같음)
	//  (카드 세로 비율은 글자 줄 높이만큼 단계마다 조금 달라짐 - 글자 · 로고 · 카드 비율을 모두 고정할 수는 없음)
	if (m_scardNameFont.GetSafeHandle()) m_scardNameFont.DeleteObject();   // 비례 글꼴은 쓰지 않음 (DrawStudioCard 는 기본 글꼴)
	if (m_scardTextFont.GetSafeHandle()) m_scardTextFont.DeleteObject();
	if (m_mode == MODE_STUDIO || TagLikeMode())
		m_catGrid.SetFixedTile(m_scardW, m_scardH);
	// 제작사 [계층] 노드 = 제작사 [격자] 카드와 같은 크기 (확대 단계 반영)
	if (m_studioTree.GetSafeHwnd() && m_mode == MODE_STUDIO)
	{
		// 접기 단추 · 연결선 · 간격은 카드 크기와 상관없이 예전(작은 노드) 크기 그대로
		m_studioTree.SetMetrics(DX(5), (std::max)(1, DX(2)), DX(44), DX(15), DX(18));   // 접기 단추 반지름 DX(5)   // 단계 사이(세로) 44: 카드 아래 접기 단추 + 가로 연결선 자리
		m_studioTree.SetColumnGap(m_catGrid.BasePad() * 2);   // 카드 사이 좌우 간격 = [격자] 보기 (칸 여백 양쪽)
		m_studioTree.SetNodeSize(m_scardW, m_scardH);
	}
}

void CRuliTissueDlg::MergeActorInto(int j, int cur, const CString& past)
{
	// j 배우를 cur 배우로 합침
	//  - 영상: j 배우(이름 · 별칭 표기) → cur 배우, 참여 별칭 = past (비우면 그 영상에서 j 가 쓰던 이름, 없으면 j 의 이름)
	//  - 배우 정보: cur 에 비어 있는 칸만 j 에서 채움, j 의 이름 · 다른 이름은 cur 의 다른 이름으로, j 항목은 삭제
	if (j < 0 || cur < 0 || j == cur || j >= static_cast<int>(m_lib.actors.size()) || cur >= static_cast<int>(m_lib.actors.size()))
		return;
	const CString dstName = m_lib.actors[cur].name;
	const CString srcName = m_lib.actors[j].name;
	// 영상: 그 배우(이름 · 별칭 표기) → 이 배우, 참여 별칭은 과거 이름으로
	for (VideoItem& v : m_lib.items)
	{
		std::vector<CString> list = CVideoLibrary::SplitList(v.actors);
		bool found = false;
		for (CString& n : list)
			if (m_lib.FindActorByAnyName(n) == j) { n = dstName; found = true; }
		if (!found)
			continue;
		std::vector<CString> credited;
		CString srcCredit;   // 그 영상에서 그 배우가 쓰던 이름 (참여 별칭)
		for (const CString& c : CVideoLibrary::SplitList(v.actorAliases))
		{
			const int who = m_lib.FindActorByAnyName(c);
			if (who == j && srcCredit.IsEmpty())
				srcCredit = c;
			if (who != j && who != cur)
				credited.push_back(c);   // 다른 배우의 참여 별칭은 그대로
		}
		const CString credit = !past.IsEmpty() ? past : (!srcCredit.IsEmpty() ? srcCredit : srcName);
		if (!CVideoLibrary::SameNameByLang(credit, dstName))
			credited.push_back(credit);   // 남는 배우 이름과 같은 이름이면 참여 별칭 없이
		v.actors = CVideoLibrary::JoinList(CVideoLibrary::SplitList(CVideoLibrary::JoinList(list)));
		v.actorAliases = CVideoLibrary::JoinList(CVideoLibrary::SplitList(CVideoLibrary::JoinList(credited)));
	}
	// 배우 정보: 비어 있는 칸만 채움
	ActorInfo& dst = m_lib.actors[cur];
	const ActorInfo src = m_lib.actors[j];
	auto fill = [](CString& d, const CString& s) { if (d.IsEmpty() && !s.IsEmpty()) d = s; };
	fill(dst.photo, src.photo);
	fill(dst.gender, src.gender);
	fill(dst.birth, src.birth);
	fill(dst.nationality, src.nationality);
	fill(dst.height, src.height);
	fill(dst.debut, src.debut);
	fill(dst.retire, src.retire);
	fill(dst.bust, src.bust);
	fill(dst.waist, src.waist);
	fill(dst.hip, src.hip);
	fill(dst.cup, src.cup);
	fill(dst.memo, src.memo);
	if (!src.urls.IsEmpty())
	{
		std::vector<CString> urls = CVideoLibrary::SplitUrls(dst.urls);
		for (const CString& u : CVideoLibrary::SplitUrls(src.urls))
			if (std::find_if(urls.begin(), urls.end(), [&](const CString& e) { return e.CompareNoCase(u) == 0; }) == urls.end())
				urls.push_back(u);
		dst.urls = CVideoLibrary::JoinUrls(urls);
	}
	dst.rating = (std::max)(dst.rating, src.rating);
	dst.favorite = dst.favorite || src.favorite;
	// 다른 이름: 그 배우의 이름 · 다른 이름 중 아직 없는 것만 뒤에 (언어별로 같은 이름은 구성요소가 많은 쪽 유지)
	std::vector<CString> al = CVideoLibrary::SplitList(dst.aliases);
	std::vector<CString> incoming = CVideoLibrary::SplitList(src.aliases);
	incoming.insert(incoming.begin(), src.name);
	for (const CString& n : incoming)
	{
		if (CVideoLibrary::SameNameByLang(n, dst.name))
			continue;
		bool done = false;
		for (CString& e : al)
		{
			if (!CVideoLibrary::SameNameByLang(e, n))
				continue;
			if (CVideoLibrary::NameLangCount(n) > CVideoLibrary::NameLangCount(e))
				e = n;
			done = true;
			break;
		}
		if (!done)
			al.push_back(n);
	}
	dst.aliases = CVideoLibrary::JoinList(al);
	m_lib.actors.erase(m_lib.actors.begin() + j);
}

void CRuliTissueDlg::OnActorMerge()
{
	// 배우 카드 오른쪽 클릭 → 다른 배우와 합치기: 고른 배우와 합친 뒤 어느 이름을 남길지 선택
	CommitDetails();
	const int src = SelectedActorIndex();
	if (src < 0 || src >= static_cast<int>(m_lib.actors.size()))
		return;
	const CString srcName = m_lib.actors[src].name;
	CActorPickDlg dlg(m_lib, CString(), this);
	dlg.m_single = true;
	dlg.m_exclude = srcName;
	dlg.m_caption = L"'" + srcName + L"' 와(과) 합칠 배우 선택";
	if (dlg.DoModal() != IDOK)
		return;
	const int dst = m_lib.FindActorByAnyName(dlg.m_result);
	if (dst < 0 || dst == src)
		return;
	const CString dstName = m_lib.actors[dst].name;

	CString msg;
	msg.Format(L"두 배우를 한 사람으로 합칩니다.\n\n  A: %s  (영상 %d개)\n  B: %s  (영상 %d개)\n\n"
		L"[예] = B 로 합침 (B 이름 유지, A 는 B 의 다른 이름)\n[아니요] = A 로 합침 (A 이름 유지, B 는 A 의 다른 이름)\n\n"
		L"합쳐지는 배우의 영상은 남는 배우로 바뀌고(참여 별칭 = 그때 쓰던 이름), 정보는 비어 있는 칸만 가져온 뒤 그 배우 항목은 삭제됩니다.",
		static_cast<LPCWSTR>(srcName), m_lib.CountVideosWithActor(srcName), static_cast<LPCWSTR>(dstName), m_lib.CountVideosWithActor(dstName));
	const int answer = AfxMessageBox(msg, MB_YESNOCANCEL | MB_ICONQUESTION);
	if (answer == IDCANCEL)
		return;
	const CString keep = (answer == IDYES) ? dstName : srcName;
	const CString gone = (answer == IDYES) ? srcName : dstName;
	MergeActorInto(m_lib.FindActor(gone), m_lib.FindActor(keep), CString());
	m_lib.CleanupActorAliases();        // 이름과 같은 별칭 정리
	m_lib.NormalizeAllVideoActors();    // 영상 배우 → 배우 이름 + 참여 별칭
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);

	ResetThumbnails();
	m_actorSelName = keep;   // 남은 배우 선택
	RebuildActorGrid();
	for (size_t row = 0; row < m_actorRows.size(); ++row)
	{
		if (m_actorRows[row] == m_lib.FindActor(keep))
		{
			SelectActorRow(static_cast<int>(row));
			m_actorGrid.EnsureVisible(static_cast<int>(row));
			break;
		}
	}
	ShowActorInfo(SelectedActorIndex());
	MarkCategoriesDirty();
	ApplyFilter();   // 영상의 배우가 바뀜
}

void CRuliTissueDlg::OnActorDelete()
{
	// 배우 탭(배우 격자): 선택한 배우를 배우 목록과 영상에서 삭제 (영상 파일·이미지 원본은 그대로)
	if (!IsActorGridMode())
		return;
	const int idx = SelectedActorIndex();
	if (idx < 0 || idx >= static_cast<int>(m_lib.actors.size()))
		return;
	if (IsActorChecked(idx))
	{
		OnActorDeleteChecked();   // 선택한 배우가 체크되어 있으면 체크한 배우 모두 삭제 (메뉴 "배우 삭제(건수)" 와 같음)
		return;
	}
	const CString name = m_lib.actors[idx].name;
	const int count = m_lib.CountVideosWithActor(name);
	CString msg;
	if (count > 0)
		msg.Format(L"배우 '%s'을(를) 삭제할까요?\n\n이 배우가 연결된 동영상 %d개에서도 빠집니다.", static_cast<LPCWSTR>(name), count);
	else
		msg.Format(L"배우 '%s'을(를) 삭제할까요?", static_cast<LPCWSTR>(name));
	if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
		return;

	// 삭제 후에는 옆 배우를 선택 (목록 순서 기준)
	const int row = m_actorSel;
	m_lib.RemoveActorFromVideos(name);
	m_lib.actors.erase(m_lib.actors.begin() + idx);
	m_lib.Save();

	m_actorSelName.Empty();
	RebuildActorGrid();
	if (!m_actorRows.empty())
	{
		const int next = (std::min)((std::max)(0, row), static_cast<int>(m_actorRows.size()) - 1);
		SelectActorRow(next);
	}
	else
		ShowActorInfo(-1);
	m_catsDirty = true;   // 다른 탭의 개수도 다시 계산
	UpdateStatus();
}

void CRuliTissueDlg::OnActorDeleteChecked()
{
	// 체크한 배우를 배우 목록과 영상에서 모두 삭제 (영상 파일 · 이미지 원본은 그대로)
	if (!IsActorGridMode())
		return;
	const std::vector<int> list = CheckedActorIndices();
	if (list.empty())
		return;
	std::vector<CString> names;
	int videos = 0;
	for (int i : list)
	{
		names.push_back(m_lib.actors[i].name);
		videos += m_lib.CountVideosWithActor(m_lib.actors[i].name);
	}
	CString msg;
	msg.Format(L"체크한 배우 %d명을 삭제할까요?\n\n", static_cast<int>(names.size()));
	for (size_t k = 0; k < names.size() && k < 15; ++k)
		msg += L"  " + names[k] + L"\n";
	if (names.size() > 15)
	{
		CString more;
		more.Format(L"  … 외 %d명\n", static_cast<int>(names.size() - 15));
		msg += more;
	}
	if (videos > 0)
	{
		CString v;
		v.Format(L"\n이 배우들이 연결된 동영상(연결 %d건)에서도 빠집니다.", videos);
		msg += v;
	}
	if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
		return;

	CommitDetails();
	const int row = m_actorSel;
	for (const CString& n : names)
	{
		m_lib.RemoveActorFromVideos(n);
		const int i = m_lib.FindActor(n);
		if (i >= 0)
			m_lib.actors.erase(m_lib.actors.begin() + i);
	}
	m_actorChecked.clear();
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);

	m_actorSelName.Empty();
	RebuildActorGrid();
	if (!m_actorRows.empty())
	{
		const int next = (std::min)((std::max)(0, row), static_cast<int>(m_actorRows.size()) - 1);
		SelectActorRow(next);
	}
	else
		ShowActorInfo(-1);
	m_catsDirty = true;   // 다른 탭의 개수도 다시 계산
	ApplyFilter();        // 영상의 배우가 바뀜
	UpdateStatus();
}

void CRuliTissueDlg::OnActorMergeChecked()
{
	// 체크한 배우 병합: 오른쪽 클릭한(선택한) 배우 기준 - 나머지 체크한 배우는 그 배우의 다른 이름으로 (영상 · 정보도 합침, 항목은 삭제)
	if (!IsActorGridMode())
		return;
	const int target = SelectedActorIndex();
	if (target < 0 || target >= static_cast<int>(m_lib.actors.size()) || !IsActorChecked(target))
		return;
	std::vector<CString> others;
	for (int i : CheckedActorIndices())
		if (i != target)
			others.push_back(m_lib.actors[i].name);
	if (others.empty())
		return;
	const CString keep = m_lib.actors[target].name;
	CString msg;
	msg.Format(L"체크한 배우 %d명을 '%s'(으)로 병합할까요?\n\n", static_cast<int>(others.size()), static_cast<LPCWSTR>(keep));
	for (size_t k = 0; k < others.size() && k < 15; ++k)
	{
		CString line;
		line.Format(L"  %s  (영상 %d개)\n", static_cast<LPCWSTR>(others[k]), m_lib.CountVideosWithActor(others[k]));
		msg += line;
	}
	if (others.size() > 15)
	{
		CString more;
		more.Format(L"  … 외 %d명\n", static_cast<int>(others.size() - 15));
		msg += more;
	}
	msg += L"\n병합되는 배우의 이름 · 다른 이름은 '" + keep + L"' 의 다른 이름으로 추가되고, 그 영상은 '" + keep + L"'(참여 별칭 = 그때 쓰던 이름)로 바뀝니다. "
		L"정보는 비어 있는 칸만 가져온 뒤 그 배우 항목은 삭제됩니다.";
	if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
		return;

	CommitDetails();
	for (const CString& n : others)
		MergeActorInto(m_lib.FindActor(n), m_lib.FindActor(keep), CString());
	m_actorChecked.clear();
	m_lib.CleanupActorAliases();        // 이름과 같은 별칭 정리
	m_lib.NormalizeAllVideoActors();    // 영상 배우 → 배우 이름 + 참여 별칭
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);

	ResetThumbnails();
	m_actorSelName = keep;   // 남은 배우 선택
	RebuildActorGrid();
	const int keepIdx = m_lib.FindActor(keep);
	for (size_t row = 0; row < m_actorRows.size(); ++row)
	{
		if (m_actorRows[row] == keepIdx)
		{
			SelectActorRow(static_cast<int>(row));
			m_actorGrid.EnsureVisible(static_cast<int>(row));
			break;
		}
	}
	ShowActorInfo(SelectedActorIndex());
	MarkCategoriesDirty();
	ApplyFilter();   // 영상의 배우가 바뀜
}

int CRuliTissueDlg::NoVideoActorRows(std::vector<int>* rows) const
{
	// 지금 보이는 배우(검색 · 성별 거르기 적용) 중 출연 영상이 없는 배우 (출연 수 = m_actorCounts, 이름 · 별칭 모두 셈)
	int n = 0;
	for (int ai : m_actorRows)
	{
		if (ai < 0 || ai >= static_cast<int>(m_lib.actors.size()))
			continue;
		CString key = m_lib.actors[ai].name;
		key.MakeLower();
		const auto it = m_actorCounts.find(key);
		if (it != m_actorCounts.end() && it->second > 0)
			continue;
		++n;
		if (rows)
			rows->push_back(ai);
	}
	return n;
}

void CRuliTissueDlg::OnActorCheckNoVideo()
{
	// 영상 없는 배우 일괄 체크 → 체크한 배우 메뉴로 한꺼번에 삭제 등 (이미 체크한 배우는 그대로 둠)
	if (!IsActorGridMode())
		return;
	std::vector<int> rows;
	NoVideoActorRows(&rows);
	for (int ai : rows)
	{
		CString key = m_lib.actors[ai].name;
		key.MakeLower();
		m_actorChecked.insert(key);
	}
	if (m_actorGrid.GetSafeHwnd())
		m_actorGrid.Invalidate(FALSE);
	CString t;
	if (rows.empty())
		t = L"영상이 없는 배우가 없습니다.";
	else
		t.Format(L"영상이 없는 배우 %d명을 체크했습니다. (체크 모두 %d명 - 체크한 배우 오른쪽 클릭으로 삭제 등)",
			static_cast<int>(rows.size()), static_cast<int>(CheckedActorIndices().size()));
	SetDlgItemText(IDC_STATIC_STATUS, t);
}

void CRuliTissueDlg::OnActorUncheckAll()
{
	m_actorChecked.clear();
	if (m_actorGrid.GetSafeHwnd())
		m_actorGrid.Invalidate(FALSE);
}

void CRuliTissueDlg::UpdateActorStudioStrip(int actorIdx)
{
	if (!m_labelStrip.GetSafeHwnd())
		return;
	// 그 배우 출연작의 제작사만 표시: 레이블 영상은 그 레이블의 상위 제작사로 셈 (상위가 없으면 영상에 지정한 제작사)
	std::map<int, int> count;   // 카드 코드(-(제작사 인덱스 + 1)) → 출연 편수
	if (actorIdx >= 0 && actorIdx < static_cast<int>(m_lib.actors.size()))
	{
		std::map<CString, int> studioCode;   // 제작사 이름(소문자) → 코드 (0 = 목록에 없는 제작사 → 표시 안 함)
		std::set<CString> seenWork;   // 분할 영상 합쳐 보기: 묶음 = 1편
		for (const VideoItem& v : m_lib.items)
		{
			bool mine = false;
			for (const CString& n : CVideoLibrary::SplitList(v.actors))
				if (m_lib.FindActorByAnyName(n) == actorIdx) { mine = true; break; }
			if (!mine)
				continue;
			CString studio;
			if (!v.label.IsEmpty())
			{
				const int li = m_lib.FindLabel(v.label);
				if (li >= 0)
					studio = m_lib.labelInfos[li].parent;
				studio.Trim();
			}
			if (studio.IsEmpty())
				studio = v.studio;
			studio.Trim();
			if (studio.IsEmpty())
				continue;
			CString key = studio;
			key.MakeLower();
			auto it = studioCode.find(key);
			if (it == studioCode.end())
			{
				const int si = m_lib.FindNamed(LIST_STUDIO, studio);
				it = studioCode.emplace(key, si >= 0 ? -(si + 1) : 0).first;
			}
			if (it->second != 0 && CountOnce(seenWork, static_cast<int>(&v - m_lib.items.data()), key))
				++count[it->second];
		}
	}
	std::vector<int> list;
	for (const auto& kv : count)
		list.push_back(kv.first);
	auto nameOf = [this](int code) -> const CString& { return (code < 0) ? m_lib.studios[-code - 1].name : m_lib.labelInfos[code].name; };
	std::sort(list.begin(), list.end(), [&](int a, int b)
	{
		if (count[a] != count[b])
			return count[a] > count[b];   // 출연 편수 많은 순, 같으면 이름 순
		return ::StrCmpLogicalW(nameOf(a), nameOf(b)) < 0;
	});
	const bool relayout = (list.size() != m_stripLabels.size()) || !m_stripForActor;
	m_stripForActor = true;
	m_stripCounts.clear();
	for (int c : list)
		m_stripCounts.push_back(count[c]);
	m_stripLabels.swap(list);
	m_labelStrip.SetCount(static_cast<int>(m_stripLabels.size()));
	if (relayout && m_layoutReady)
	{
		CRect client;
		GetClientRect(&client);
		LayoutControls(client.Width(), client.Height());
	}
	m_labelStrip.Invalidate(FALSE);
}

CBitmap* CRuliTissueDlg::GetActorPortrait(int actorIdx, int w, int h)
{
	if (actorIdx < 0 || actorIdx >= static_cast<int>(m_lib.actors.size()) || w <= 0 || h <= 0)
		return nullptr;
	const ActorInfo& a = m_lib.actors[actorIdx];
	if (a.photo.IsEmpty())
		return nullptr;
	CString key;
	key.Format(L"%s|%dx%d", static_cast<LPCWSTR>(a.photo), w, h);
	key.MakeLower();
	auto it = m_actorPortraits.find(key);
	if (it != m_actorPortraits.end())
		return it->second.get();   // 없으면 nullptr 이 저장되어 있음 (다시 읽지 않음)

	std::unique_ptr<CBitmap> bmp;
	CImage img;
	if (::PathFileExistsW(a.photo) && LoadImageFileSfw(img, a.photo) && !img.IsNull())   // SFW: 모자이크
	{
		CClientDC screen(this);
		bmp = std::make_unique<CBitmap>();
		bmp->CreateCompatibleBitmap(&screen, w, h);
		CDC mem;
		mem.CreateCompatibleDC(&screen);
		CBitmap* old = mem.SelectObject(bmp.get());
		mem.FillSolidRect(0, 0, w, h, kCardImage);
		// 카드를 꽉 채우도록 확대 (가로는 가운데, 세로는 얼굴이 보이게 위쪽 기준으로 자름)
		const double iw = img.GetWidth(), ih = img.GetHeight();
		const double scale = (std::max)(w / iw, h / ih);
		const int sw = (std::max)(1, static_cast<int>(w / scale));
		const int sh = (std::max)(1, static_cast<int>(h / scale));
		const int sx = (std::max)(0, static_cast<int>((iw - sw) / 2));
		const int sy = (std::max)(0, static_cast<int>((ih - sh) * 0.15));
		mem.SetStretchBltMode(HALFTONE);
		::SetBrushOrgEx(mem.GetSafeHdc(), 0, 0, nullptr);
		img.StretchBlt(mem.GetSafeHdc(), 0, 0, w, h, sx, sy, sw, sh, SRCCOPY);
		mem.SelectObject(old);
	}
	CBitmap* result = bmp.get();
	m_actorPortraits[key] = std::move(bmp);
	return result;
}

int CRuliTissueDlg::ActorGridOwner::GridGetCount()
{
	if (dlg->ActorTreemapActive())
		return 0;   // [트리맵] 보기: 카드 없이 도구줄 + 차트만
	return static_cast<int>(dlg->m_actorRows.size());
}

int CRuliTissueDlg::ActorGridOwner::GridGetSel()
{
	return dlg->m_actorSel;
}

void CRuliTissueDlg::ActorGridOwner::GridSetSel(int row)
{
	dlg->SelectActorRow(row);
}

void CRuliTissueDlg::ActorGridOwner::GridGetItem(int row, int& image, CString& name, CString& line2, CString& line3)
{
	image = 0;
	if (row < 0 || row >= static_cast<int>(dlg->m_actorRows.size()))
		return;
	const int idx = dlg->m_actorRows[row];
	const ActorInfo& a = dlg->m_lib.actors[idx];
	image = dlg->GetActorThumbIndex(idx);
	name = a.name;

	CString key = a.name;
	key.MakeLower();
	auto it = dlg->m_actorCounts.find(key);
	// 둘째 줄: 나이 · 출연 수
	line2.Format(L"출연 %d편", it != dlg->m_actorCounts.end() ? it->second : 0);
	const int age = CVideoLibrary::CalcAge(a.birth);
	if (age >= 0)
	{
		CString t;
		t.Format(L"%d세 · ", age);
		line2 = t + line2;
	}

	// 셋째 줄(2줄): 국적 · 키 · 데뷔 → 별칭 → 메모
	std::vector<CString> parts;
	if (!a.gender.IsEmpty())      parts.push_back(a.gender);
	if (!a.nationality.IsEmpty()) parts.push_back(a.nationality);
	if (!a.height.IsEmpty())      parts.push_back(a.height + L"cm");
	if (!a.debut.IsEmpty())       parts.push_back(L"데뷔 " + a.debut.Left(4));
	if (!a.retire.IsEmpty())      parts.push_back(L"은퇴 " + a.retire.Left(4));
	if (!a.aliases.IsEmpty())     parts.push_back(L"별칭: " + a.aliases);
	if (!a.memo.IsEmpty())        parts.push_back(a.memo);
	line3.Empty();
	for (const CString& p : parts)
	{
		if (!line3.IsEmpty()) line3 += L" · ";
		line3 += p;
	}
}

void CRuliTissueDlg::ActorGridOwner::GridActivate(int row)
{
	dlg->DrillIntoActor(row);
}

void CRuliTissueDlg::ActorGridOwner::GridKey(UINT vk)
{
	switch (vk)
	{
	case VK_F2:    dlg->OnActorEdit(); break;
	case VK_DELETE: dlg->OnActorDelete(); break;
	case VK_SPACE: dlg->OnActorShowVideos(); break;
	case VK_F5:    dlg->OnBnClickedRefresh(); break;
	case 'A':
		if ((::GetKeyState(VK_CONTROL) & 0x8000) && dlg->CheckAllCount() > 0)
			dlg->OnCheckAll();   // Ctrl+A: 지금 보이는 배우 모두 체크
		break;
	case 'F':
		if (::GetKeyState(VK_CONTROL) & 0x8000)
		{
			dlg->m_editSearch.SetFocus();
			dlg->m_editSearch.SetSel(0, -1);
		}
		break;
	}
}

void CRuliTissueDlg::OnNewActor()
{
	CommitDetails();
	CString name;
	if (!AskNewName(L"새 배우", L"배우 이름", name))
		return;
	const int exist = m_lib.FindActorByAnyName(name);
	if (exist >= 0)
	{
		AfxMessageBox(L"같은 이름(또는 별칭)의 배우가 이미 있습니다.", MB_ICONINFORMATION);
		OpenActorManager(m_lib.actors[exist].name);
		return;
	}
	ActorInfo a;
	a.name = name;
	m_lib.actors.push_back(a);
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
	m_actorSelName = name;
	RebuildActorGrid();
	OpenActorManager(name);   // 바로 정보 입력 (사진 · 생년월일 등)
}

int CRuliTissueDlg::CastCardH()
{
	return m_stripCardW * 4 / 3 + m_cardLine + DX(6);   // 사진 3:4 + 이름 한 줄
}

void CRuliTissueDlg::CheckCastHover()
{
	// 영상 카드(가로 격자) 아래 배우 수에 마우스를 0.25초 올려 두면 카드 아래에 출연 배우 카드를 작게 (여러 명이면 좌우로)
	int item = -1, kind = 0;
	CRect cardScreen, zoneScreen;
	CPoint cur;
	::GetCursorPos(&cur);
	GUITHREADINFO gti = { sizeof(gti) };
	const bool inMenu = ::GetGUIThreadInfo(::GetCurrentThreadId(), &gti) && (gti.flags & (GUI_INMENUMODE | GUI_POPUPMENUMODE));
	const bool gridOk = ShowVideoDetail() && !VideoListActive() && !YearViewActive() && !VideoImageCardActive()
		&& m_grid.GetSafeHwnd() && m_grid.IsWindowVisible() && ::GetForegroundWindow() == GetSafeHwnd() && !inMenu;
	bool inPkg = false;   // [패키지] 팝업의 [격자] 카드 아래 개수 자리
	if (VideoPortraitActive() && m_pkgHoverG >= 0 && m_pkgPopup.GetSafeHwnd() && m_pkgPopup.IsWindowVisible() && !m_pkgPopup.IsFading()
		&& ::GetForegroundWindow() == GetSafeHwnd() && !inMenu)
	{
		CRect pr;
		m_pkgPopup.GetWindowRect(&pr);
		const int row = GridRowOf(m_pkgHoverG);
		if (pr.PtInRect(cur) && row >= 0 && row < static_cast<int>(m_view.size()))
		{
			CPoint pt = cur;
			m_pkgPopup.ScreenToClient(&pt);
			const CRect card(0, 0, m_vcardW, m_vcardH);
			CRect zone;
			if (VideoCardCountZone(m_pkgHoverG, card, 1, zone, true) && zone.PtInRect(pt))
				kind = 1;   // 배우 수
			else if (VideoCardCountZone(m_pkgHoverG, card, 0, zone, true) && zone.PtInRect(pt))
				kind = 2;   // 태그 수
			if (kind != 0)
			{
				item = m_view[row];
				cardScreen = card;
				zoneScreen = zone;
				m_pkgPopup.ClientToScreen(&cardScreen);
				m_pkgPopup.ClientToScreen(&zoneScreen);
				inPkg = true;
			}
		}
	}
	bool inHome = false;   // 홈 패키지 팝업 카드 아래 개수 자리 (영상 [패키지] 팝업과 같게)
	if (!inPkg && m_homeOn && ::GetForegroundWindow() == GetSafeHwnd() && !inMenu)
	{
		const int hItem = m_homeView.PopupItem();
		CWnd* hp = m_homeView.PopupWindow();
		CRect pr;
		if (hItem >= 0 && hp)
			hp->GetWindowRect(&pr);
		if (hItem >= 0 && hp && pr.PtInRect(cur))
		{
			CPoint pt = cur;
			hp->ScreenToClient(&pt);
			CRect card;
			hp->GetClientRect(&card);
			CRect zone;
			if (VideoCardCountZoneItem(hItem, card, card.Height(), 1, zone) && zone.PtInRect(pt))
				kind = 1;   // 배우 수
			else if (VideoCardCountZoneItem(hItem, card, card.Height(), 0, zone) && zone.PtInRect(pt))
				kind = 2;   // 태그 수
			if (kind != 0)
			{
				item = hItem;
				cardScreen = card;
				zoneScreen = zone;
				hp->ClientToScreen(&cardScreen);
				hp->ClientToScreen(&zoneScreen);
				inHome = true;
			}
		}
	}
	if (gridOk && !inHome)
	{
		CRect gr;
		m_grid.GetWindowRect(&gr);
		if (gr.PtInRect(cur))
		{
			CPoint pt = cur;
			m_grid.ScreenToClient(&pt);
			const int g = m_grid.HitTest(pt);
			const int row = (g >= 0) ? GridRowOf(g) : -1;
			CRect card, zone;
			if (row >= 0 && row < static_cast<int>(m_view.size()) && m_grid.GetCardRect(g, card))
			{
				if (VideoCardCountZone(g, card, 1, zone) && zone.PtInRect(pt))
					kind = 1;   // 배우 수
				else if (VideoCardCountZone(g, card, 0, zone) && zone.PtInRect(pt))
					kind = 2;   // 태그 수
			}
			if (kind != 0)
			{
				item = m_view[row];
				cardScreen = card;
				zoneScreen = zone;
				m_grid.ClientToScreen(&cardScreen);
				m_grid.ClientToScreen(&zoneScreen);
			}
		}
	}
	if (item != m_castItem || kind != m_castKind)
	{
		// 개수 자리 배경 강조: 예전 카드 · 새 카드 다시 그림
		if (!m_castCardRect.IsRectEmpty())
		{
			if (m_castInHome)
			{
				if (CWnd* hp = m_homeView.PopupWindow())
					hp->Invalidate(FALSE);   // 홈 패키지 팝업 카드
			}
			else if (m_castInPkg)
			{
				if (m_pkgPopup.GetSafeHwnd())
					m_pkgPopup.Invalidate(FALSE);   // [패키지] 팝업 카드
			}
			else
				m_grid.InvalidateRect(m_castCardRect, FALSE);
		}
		m_castCardRect.SetRectEmpty();
		m_castInPkg = inPkg;
		m_castInHome = inHome;
		if (item >= 0)
		{
			m_castCardRect = cardScreen;
			if (inHome)
			{
				if (CWnd* hp = m_homeView.PopupWindow())
					hp->Invalidate(FALSE);
			}
			else if (inPkg)
				m_pkgPopup.Invalidate(FALSE);
			else
			{
				m_grid.ScreenToClient(&m_castCardRect);
				m_grid.InvalidateRect(m_castCardRect, FALSE);
			}
		}
		m_castItem = item;
		m_castKind = kind;
		m_castTick = ::GetTickCount64();
		m_castPopup.Hide();
		return;
	}
	if (item < 0 || ::GetTickCount64() < m_castTick + 250)
		return;
	if (m_castPopup.GetSafeHwnd() && m_castPopup.IsWindowVisible())
		return;   // 이미 보임
	const CRect anchorBox(zoneScreen.left, cardScreen.top, zoneScreen.right, cardScreen.bottom);   // 카드 아래 (가로 가운데는 개수 자리)
	if (kind == 2)
	{
		// 태그 수: 태그 칩 ([리스트] 태그 칸과 같은 칩), 폭은 최대 DX(320) 안에서 줄바꿈 - 모두 보이는 높이로
		m_castTags = m_lib.items[item].tags;
		CClientDC dc(this);
		CFont* of = dc.SelectObject(m_listFont.GetSafeHandle() ? &m_listFont : GetFont());   // DrawListTagChips 와 같은 글꼴
		TEXTMETRIC tm = {};
		dc.GetTextMetrics(&tm);
		const int chipH = tm.tmHeight + 6, padX = 7, gap = 4, margin = 4;
		const int maxInner = DX(320);
		int x = 0, lines = 0, widest = 0;
		for (const CString& raw : CVideoLibrary::SplitList(m_castTags))
		{
			CString t = raw;
			t.Trim();
			if (t.IsEmpty())
				continue;
			const int w = (std::min)(maxInner, TextFB::Width(&dc, t) + padX * 2);
			if (lines == 0)
				lines = 1;
			if (x > 0 && x + w > maxInner)
			{
				++lines;
				x = 0;
			}
			x += w;
			widest = (std::max)(widest, x);
			x += gap;
		}
		dc.SelectObject(of);
		if (lines == 0)
			return;
		const int w = widest + margin * 2 + 2;
		const int hgt = lines * (chipH + gap) - gap + margin * 2 + 1;
		m_castPopup.Invalidate(FALSE);
		m_castPopup.ShowNear(anchorBox, CSize(w, hgt), true);
		return;
	}
	// 출연 배우 (DB 에 있는 배우만, 이름 또는 별칭으로)
	std::vector<int> actors;
	for (const CString& n : CVideoLibrary::SplitList(m_lib.items[item].actors))
	{
		const int ai = m_lib.FindActorByAnyName(n);
		if (ai >= 0 && std::find(actors.begin(), actors.end(), ai) == actors.end())
			actors.push_back(ai);
	}
	if (actors.empty())
		return;
	// 화면 폭에 들어가는 만큼 (넘치면 마지막 칸에 "+N")
	MONITORINFO mi = { sizeof(mi) };
	CRect work(0, 0, ::GetSystemMetrics(SM_CXSCREEN), ::GetSystemMetrics(SM_CYSCREEN));
	if (::GetMonitorInfoW(::MonitorFromPoint(cur, MONITOR_DEFAULTTONEAREST), &mi))
		work = mi.rcWork;
	const int pad = DX(5), gap = DX(4), moreW = DX(28);
	const int fit = (std::max)(1, (work.Width() - pad * 2 + gap) / (m_stripCardW + gap));
	m_castMore = 0;
	if (static_cast<int>(actors.size()) > fit)
	{
		const int keep = (std::max)(1, (work.Width() - pad * 2 - moreW) / (m_stripCardW + gap));
		m_castMore = static_cast<int>(actors.size()) - keep;
		actors.resize(keep);
	}
	m_castActors = actors;
	const int n = static_cast<int>(m_castActors.size());
	const int w = pad * 2 + n * m_stripCardW + (n - 1) * gap + (m_castMore > 0 ? gap + moreW : 0);
	const int h = pad * 2 + CastCardH();
	// 카드 아래 (가로 가운데는 배우 수 자리), 아래 공간이 없으면 위
	m_castPopup.Invalidate(FALSE);
	m_castPopup.ShowNear(anchorBox, CSize(w, h), true);
}

void CRuliTissueDlg::OnBnClickedDrillViewGrid() { SetActorDrillView(0); }

void CRuliTissueDlg::OnBnClickedDrillViewYear() { SetActorDrillView(1); }

void CRuliTissueDlg::SetActorDrillView(int mode)
{
	// 배우 출연작 화면: [격자] ↔ [연도별] (레지스트리에 저장, 다음에 배우를 열 때도 같은 보기)
	mode = (mode == 1) ? 1 : 0;
	for (int i = 0; i < 2; ++i)
		if (m_drillViewBtns[i].GetSafeHwnd())
			m_drillViewBtns[i].SetChecked(i == mode);
	if (mode == m_actorDrillView)
		return;
	m_actorDrillView = mode;
	AfxGetApp()->WriteProfileInt(L"Settings", L"ActorDrillView", mode);
	m_yearViewActor = -1;   // 다시 만들 때 스크롤을 처음으로
	ApplyFilter();          // 연도별은 페이지를 나누지 않음 → 목록을 다시
	SetupActorCards();      // 격자로 돌아오면 [가로|세로] 값의 칸 크기
	UpdateLeftPane();       // 보이기 / 숨기기 + 다시 배치
	m_grid.Refresh();
	if (mode == 1)
		m_yearView.SetFocus();
}

void CRuliTissueDlg::OnGenderButton(UINT nID)
{
	SetActorGender(static_cast<int>(nID) - IDC_ACTOR_GENDER_ALL);
}

void CRuliTissueDlg::SetActorGender(int g)
{
	// 배우 격자 성별 거르기 (레지스트리에 저장) - 첫 페이지부터
	g = (std::max)(0, (std::min)(2, g));
	for (int i = 0; i < 3; ++i)
		if (m_genderBtns[i].GetSafeHwnd())
			m_genderBtns[i].SetChecked(i == g);
	if (g == m_actorGender)
		return;
	m_actorGender = g;
	AfxGetApp()->WriteProfileInt(L"Settings", L"ActorGender", g);
	m_pageActor = 0;
	RebuildActorGrid();
	m_actorGrid.ScrollToTop();
	if (m_actorSel < 0)
		ShowActorInfo(-1);   // 고르던 배우가 걸러져 빠졌으면 오른쪽 정보도 비움
	m_actorGrid.SetFocus();
}

void CRuliTissueDlg::OnActorViewButton(UINT nID)
{
	SetActorView(static_cast<int>(nID) - IDC_ACTOR_VIEW_GRID);
}

void CRuliTissueDlg::SetActorView(int v)
{
	// 배우 탭 [격자] / [트리맵] (레지스트리에 저장) - 트리맵은 페이지 없이 거른 배우 전체
	v = (v == 1) ? 1 : 0;
	for (int i = 0; i < 2; ++i)
		if (m_actorViewBtns[i].GetSafeHwnd())
			m_actorViewBtns[i].SetChecked(i == v);
	if (v == m_actorView)
		return;
	m_actorView = v;
	AfxGetApp()->WriteProfileInt(L"Settings", L"ActorViewMode", v);
	UpdateLeftPane();   // 버튼 · 콤보 · 차트 보이기, 도구줄 다시 배치
	RebuildActorGrid();
	m_actorGrid.ScrollToTop();
	CRect client;
	GetClientRect(&client);
	LayoutControls(client.Width(), client.Height());
	if (v == 1 && m_treemap.GetSafeHwnd())
		m_treemap.SetFocus();
	else
		m_actorGrid.SetFocus();
}

void CRuliTissueDlg::OnCbnSelchangeTreemapBasis()
{
	const int sel = m_comboTmBasis.GetCurSel();
	const int b = (sel == 1) ? 1 : 0;
	if (b == m_treemapBasis)
		return;
	m_treemapBasis = b;
	AfxGetApp()->WriteProfileInt(L"Settings", L"TreemapBasis", b);
	RebuildTreemap();
}

void CRuliTissueDlg::LayoutTreemap()
{
	if (!m_treemap.GetSafeHwnd() || !m_actorGrid.GetSafeHwnd())
		return;
	if (!ActorTreemapActive())
	{
		if (m_treemap.IsWindowVisible())
			m_treemap.ShowWindow(SW_HIDE);
		return;
	}
	CRect hc;
	m_actorGrid.GetClientRect(&hc);
	const int top = (std::min)(static_cast<int>(hc.bottom), m_actorGrid.HeaderHeight());   // 카드가 없어 스크롤 없음
	const int pad = DX(4);
	const CRect want(hc.left + pad, top, hc.right - pad, (std::max)(top, static_cast<int>(hc.bottom) - pad));
	CRect cur;
	m_treemap.GetWindowRect(&cur);
	m_actorGrid.ScreenToClient(&cur);
	if (cur != want)
		m_treemap.MoveWindow(want, TRUE);
	if (!m_treemap.IsWindowVisible())
		m_treemap.ShowWindow(SW_SHOW);
}

void CRuliTissueDlg::RebuildTreemap()
{
	// 배우 [트리맵]: 거른 배우(성별 · 검색) 각각의 값 = 출연작 파일 크기 합 [용량] / 출연작 수 [영상수]
	//  퍼센트는 표시하는 배우 값의 합 기준 (여러 배우가 나오는 영상은 배우마다 셈) - 값이 작은 배우가 많으면 뒤쪽은 "기타" 로 묶음
	if (!m_treemap.GetSafeHwnd() || m_actorView != 1)
		return;
	std::vector<CTreemapView::Item> items;
	items.reserve(m_actorRows.size());
	double total = 0;
	for (size_t row = 0; row < m_actorRows.size(); ++row)
	{
		const ActorInfo& a = m_lib.actors[m_actorRows[row]];
		CString key = a.name;
		key.MakeLower();
		double v = 0;
		if (m_treemapBasis == 0)
		{
			auto it = m_actorBytes.find(key);
			v = (it != m_actorBytes.end()) ? static_cast<double>(it->second) : 0.0;
		}
		else
		{
			auto it = m_actorCounts.find(key);
			v = (it != m_actorCounts.end()) ? static_cast<double>(it->second) : 0.0;
		}
		if (v <= 0)
			continue;
		total += v;
		CTreemapView::Item item;
		// 칸 글자: 한글 이름 / 영어 이름 / 일본어 이름 ("한글(English, 日本語)" 에서 언어별로, 한글이 없으면 괄호 앞 이름이 첫 줄)
		CString ko, en, ja;
		CVideoLibrary::SplitNameByLang(a.name, ko, en, ja);
		if (ko.IsEmpty())
		{
			CString head = a.name;
			int po = head.Find(L'(');
			const int pw = head.Find(L'\xFF08');   // 전각 괄호
			if (pw >= 0 && (po < 0 || pw < po))
				po = pw;
			if (po > 0)
				head = head.Left(po);
			head.Trim();
			ko = head.IsEmpty() ? a.name : head;
			if (ko == en) en.Empty();   // 첫 줄과 같은 이름은 두 번 쓰지 않음
			if (ko == ja) ja.Empty();
		}
		item.label = ko;
		item.sub1 = en;
		item.sub2 = ja;
		item.value = v;
		item.tag = static_cast<int>(row);
		items.push_back(item);
	}
	// 큰 순서로 최대 kMax 명, 나머지는 "기타 (N명)" 한 칸 (너무 작은 칸이 수백 개 생기지 않게)
	const size_t kMax = 80;
	std::sort(items.begin(), items.end(), [](const CTreemapView::Item& x, const CTreemapView::Item& y) { return x.value > y.value; });
	if (items.size() > kMax)
	{
		double rest = 0;
		for (size_t i = kMax; i < items.size(); ++i)
			rest += items[i].value;
		CTreemapView::Item other;
		other.label.Format(L"기타 (%d명)", static_cast<int>(items.size() - kMax));
		other.value = rest;
		other.tag = -1;
		items.resize(kMax);
		items.push_back(other);
	}
	m_treemap.SetItems(std::move(items), total);
	m_treemap.SetSelectedTag(m_actorSel >= 0 ? m_actorSel : -2);
}

void CRuliTissueDlg::RebuildYearView()
{
	// m_view(출연작, 검색 · 별점 거르기 적용) → 연도 줄(세로) × 1~12월 칸(가로) (발매일 "YYYY-MM-DD" / "YYYY.MM.DD", 월을 모르면 "?" 칸, 연도가 없으면 "날짜 없음" 줄)
	if (!m_yearView.GetSafeHwnd())
		return;
	std::vector<int> rows(m_view.size());
	for (size_t i = 0; i < rows.size(); ++i)
		rows[i] = static_cast<int>(i);
	std::stable_sort(rows.begin(), rows.end(), [this](int a, int b)   // 같은 달 안에서는 발매일 순
	{
		return m_lib.items[m_view[a]].release.Compare(m_lib.items[m_view[b]].release) < 0;
	});
	// 나눠진 영상(파트): 첫 번째 파트 카드만, 나머지 파트는 그 카드에 묶음 (카드 위 1 · 2 … 칸으로 고름)
	std::map<CString, std::vector<std::pair<int, int>>> groups;   // 묶음 → (파트 번호, 행)
	for (int row : rows)
	{
		CString key;
		int num = 0;
		if (SplitPartName(m_lib.items[m_view[row]].path, key, num))
		{
			const auto it = m_partTotal.find(key);
			if (it != m_partTotal.end() && it->second > 1)
				groups[key].push_back({ num, row });
		}
	}
	std::map<int, std::vector<int>> parts;   // 카드 행 → 파트 행들 (번호 순)
	std::set<int> hiddenParts;               // 카드로 따로 그리지 않는 파트 행
	for (auto& kv : groups)
	{
		auto& list = kv.second;
		if (list.size() < 2)
			continue;
		std::sort(list.begin(), list.end());
		std::vector<int> rowsOfGroup;
		for (const auto& pr : list)
			rowsOfGroup.push_back(pr.second);
		for (size_t i = 1; i < rowsOfGroup.size(); ++i)
			hiddenParts.insert(rowsOfGroup[i]);
		parts[rowsOfGroup[0]] = std::move(rowsOfGroup);
	}
	std::map<int, CYearView::Column> years;
	CYearView::Column noDate;
	noDate.title = L"날짜 없음";
	bool anyNoDate = false;
	for (int row : rows)
	{
		if (hiddenParts.count(row))
			continue;   // 2번째 이후 파트는 첫 파트 카드에 묶음
		const CString& rel = m_lib.items[m_view[row]].release;
		int y = 0, mo = 0;
		if (rel.GetLength() >= 4 && iswdigit(rel[0]) && iswdigit(rel[1]) && iswdigit(rel[2]) && iswdigit(rel[3]))
			y = _wtoi(rel.Left(4));
		if (rel.GetLength() >= 7 && iswdigit(rel[5]))
			mo = _wtoi(rel.Mid(5, 2));
		if (y < 1900 || y > 3000)
		{
			noDate.months[12].push_back(row);
			anyNoDate = true;
			continue;
		}
		CYearView::Column& col = years[y];
		if (col.title.IsEmpty())
			col.title.Format(L"%d년", y);
		col.months[(mo >= 1 && mo <= 12) ? mo - 1 : 12].push_back(row);
	}
	std::vector<CYearView::Column> cols;
	for (auto& kv : years)
		cols.push_back(std::move(kv.second));   // 오래된 연도부터
	if (anyNoDate)
		cols.push_back(std::move(noDate));
	// 배우 이름별 카드 배경색: 별칭 변경 이력(… 별칭2 → 별칭1 → 대표 이름, 괄호 부분 빼고 같은 이름은 하나로 — 배우 상세 이력과 같은 순서)의
	// 이름마다 고유색, 영상의 배우 칸에 그 배우가 적힌 이름의 색으로 카드 뒤를 칠함
	std::vector<std::pair<CString, COLORREF>> legend;
	std::map<int, COLORREF> cardColors;
	if (m_drillActorIdx >= 0 && m_drillActorIdx < static_cast<int>(m_lib.actors.size()))
	{
		auto stripParen = [](const CString& name)   // "나기 히카루(Hikaru Nagi)" → "나기 히카루"
		{
			int p = name.Find(L'(');
			const int pw = name.Find(L'\xFF08');
			if (p < 0 || (pw >= 0 && pw < p)) p = pw;
			CString s = (p > 0) ? name.Left(p) : name;
			s.Trim();
			if (s.IsEmpty())
			{
				s = name;
				s.Trim();
			}
			return s;
		};
		static const COLORREF kNameColors[] = {
			RGB(0xE5, 0x73, 0x73), RGB(0x4F, 0xA8, 0xE0), RGB(0x66, 0xBB, 0x6A), RGB(0xFF, 0xA7, 0x26), RGB(0xAB, 0x6F, 0xD0),
			RGB(0xEC, 0x6F, 0xA0), RGB(0x26, 0xA6, 0x9A), RGB(0xC0, 0xCA, 0x33), RGB(0xA1, 0x88, 0x7F), RGB(0x78, 0x90, 0x9C) };
		const ActorInfo& actor = m_lib.actors[m_drillActorIdx];
		std::vector<CString> names;   // 이력 순서 (오래된 이름 → 대표 이름)
		const std::vector<CString> als = CVideoLibrary::SplitList(actor.aliases);
		for (auto it = als.rbegin(); it != als.rend(); ++it)
			names.push_back(stripParen(*it));
		names.push_back(stripParen(actor.name));
		std::vector<CString> uniq;    // 같은 이름은 하나로 (대표 이름 쪽을 남김)
		for (auto it = names.rbegin(); it != names.rend(); ++it)
		{
			bool dup = it->IsEmpty();
			for (const CString& u : uniq)
				if (u.CompareNoCase(*it) == 0) { dup = true; break; }
			if (!dup)
				uniq.insert(uniq.begin(), *it);
		}
		// 색 순서는 배우마다 무작위 (배우 대표 이름으로 정한 시드 → 같은 배우는 언제 열어도 같은 색, 이름이 10개 이하면 서로 다른 색)
		size_t order[_countof(kNameColors)];
		for (size_t i = 0; i < _countof(order); ++i)
			order[i] = i;
		{
			CString seedName = actor.name;
			seedName.MakeLower();
			UINT32 h = 2166136261u;   // FNV-1a
			for (int i = 0; i < seedName.GetLength(); ++i)
			{
				h ^= static_cast<UINT32>(seedName[i]);
				h *= 16777619u;
			}
			UINT32 s = h ? h : 0x9E3779B9u;
			for (size_t i = _countof(order) - 1; i > 0; --i)   // Fisher-Yates (xorshift32)
			{
				s ^= s << 13; s ^= s >> 17; s ^= s << 5;
				std::swap(order[i], order[s % (i + 1)]);
			}
		}
		for (size_t i = 0; i < uniq.size(); ++i)
			legend.push_back({ uniq[i], kNameColors[order[i % _countof(order)]] });
		for (const CYearView::Column& col : cols)
			for (const auto& month : col.months)
				for (int row : month)
				{
					// 이 작품에서 쓴 이름: 참여 별칭(actorAliases)에 이 배우의 별칭이 있으면 그것, 없으면 배우 칸 이름
					//  (배우 칸은 대표 이름으로 정리되어 저장되므로 과거 이름은 참여 별칭에 있음 — NormalizeVideoActors)
					const VideoItem& vi = m_lib.items[m_view[row]];
					std::vector<CString> candidates;
					for (const CString& c : CVideoLibrary::SplitList(vi.actorAliases))
						if (m_lib.FindActorByAnyName(c) == m_drillActorIdx)
							candidates.push_back(c);
					for (const CString& n : CVideoLibrary::SplitList(vi.actors))
					{
						const int who = m_lib.FindActorByAnyName(n);
						if (who < 0 || who == m_drillActorIdx)
							candidates.push_back(n);   // 다른 배우는 빼고
					}
					for (const CString& n : candidates)
					{
						const CString s = stripParen(n);
						bool found = false;
						for (const auto& lg : legend)
							if (lg.first.CompareNoCase(s) == 0) { cardColors[row] = lg.second; found = true; break; }
						if (found)
							break;
					}
				}
	}
	const bool reset = (m_yearViewActor != m_drillActorIdx);
	m_yearViewActor = m_drillActorIdx;
	m_yearCardColors = cardColors;   // 카드 커버의 빈 영역도 같은 색 (m_onDrawCard)
	m_yearView.SetCardColors(std::move(cardColors));
	m_yearView.SetLegend(std::move(legend));
	m_yearView.SetCardSize(YearCardW(), YearCardH());
	m_yearView.SetData(std::move(cols), std::move(parts), reset);
	m_yearView.SetSelected(GetSelectedRow());
}

void CRuliTissueDlg::RefreshActorStrip()
{
	if (!m_actorStrip.GetSafeHwnd())
		return;
	if (m_namedActors && m_mode == MODE_STUDIO && m_drill.IsEmpty())
	{
		m_actorStrip.Invalidate(FALSE);   // 제작사 탭 상세의 출연 배우 카드는 그대로 (배우 정보만 다시 그림)
		return;
	}
	CString text;
	m_editActors.GetWindowText(text);
	std::vector<int> list;
	for (const CString& n : CVideoLibrary::SplitList(text))
	{
		const int idx = m_lib.FindActorByAnyName(n);   // 별칭으로 적혀 있어도 그 배우
		if (idx >= 0 && std::find(list.begin(), list.end(), idx) == list.end())
			list.push_back(idx);
	}
	m_stripActors.swap(list);
	m_actorStrip.SetCount(static_cast<int>(m_stripActors.size()));
	m_actorStrip.Invalidate(FALSE);
}

void CRuliTissueDlg::OpenActorFromStrip(int i)
{
	if (i < 0 || i >= static_cast<int>(m_stripActors.size()))
		return;
	GoToActor(m_stripActors[i]);
}

void CRuliTissueDlg::GoToActor(int idx)
{
	if (idx < 0 || idx >= static_cast<int>(m_lib.actors.size()))
		return;

	CommitDetails();
	const CString name = m_lib.actors[idx].name;   // 저장하면서 목록이 바뀌어도 이름으로 다시 찾음
	m_actorSelName = name;   // 배우 탭으로 바뀌면 이 배우를 선택
	if (m_mode != MODE_ACTOR)
	{
		m_gotoActorName = name;   // 탭 전환은 배우 선택을 풀므로 이 배우만 넘김
		OnModeChanged(IDC_RADIO_ACTOR);
		m_gotoActorName.Empty();
	}
	else if (!m_drill.IsEmpty())
	{
		BackToList();   // 출연작 화면이면 배우 목록으로 나옴
		m_actorSelName = name;
	}
	idx = m_lib.FindActor(name);
	if (idx < 0)
		return;
	if (SelectedActorIndex() != idx)
	{
		// 검색어 때문에 목록에 없으면 검색을 지우고 다시
		m_editSearch.SetWindowText(L"");
		RebuildActorGrid();
	}
	for (size_t row = 0; row < m_actorRows.size(); ++row)
	{
		if (m_actorRows[row] == idx)
		{
			SelectActorRow(static_cast<int>(row));
			m_actorGrid.EnsureVisible(static_cast<int>(row));
			break;
		}
	}
	m_actorGrid.SetFocus();
}
