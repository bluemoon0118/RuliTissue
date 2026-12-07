#include "pch.h"
#include "RuliTissueDlgShared.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// 메인 창 - 제작사 · 레이블 · 태그 · 컬렉션: 분류 목록 만들기, 카드 목록(격자 / 리스트 / [계층] 트리) 선택 · 체크 · 삭제 · 합치기,
//  제작사 / 태그 / 컬렉션 정보 칸 · 메모, 새 제작사 / 레이블 / 태그 / 컬렉션
//  (CRuliTissueDlg 를 주제별 .cpp 로 나눈 것 - 선언은 RuliTissueDlg.h)

std::vector<CString> CRuliTissueDlg::GetCategoryValues(const VideoItem& v, int mode)
{
	std::vector<CString> out;
	const CString* src = nullptr;
	switch (mode)
	{
	case MODE_ACTOR:  src = &v.actors; break;
	case MODE_STUDIO: src = &v.studio; break;
	case MODE_TAG:    src = &v.tags;   break;
	case MODE_COLLECTION: src = &v.collections; break;
	default:          return out;
	}

	if (mode == MODE_STUDIO)
	{
		CString t = *src;
		t.Trim();
		if (!t.IsEmpty())
			out.push_back(t);
		return out;
	}

	// 배우 / 태그: 쉼표로 구분
	int pos = 0;
	for (;;)
	{
		const int p = CVideoLibrary::FindListComma(*src, pos);
		CString t = (p < 0) ? src->Mid(pos) : src->Mid(pos, p - pos);
		t.Trim();
		if (!t.IsEmpty())
			out.push_back(t);
		if (p < 0) break;
		pos = p + 1;
	}
	return out;
}

void CRuliTissueDlg::UpdateCategoryHeader()
{
	static const wchar_t* const kTitles[] = { L"", L"배우", L"제작사", L"태그", L"컬렉션" };
	LVCOLUMN col = {};
	col.mask = LVCF_TEXT;
	col.pszText = const_cast<LPWSTR>(kTitles[m_mode]);
	m_listCat.SetColumn(0, &col);
}

void CRuliTissueDlg::MarkCategoriesDirty()
{
	// 목록 알림 처리 중에 분류 목록을 다시 만들지 않도록 메시지로 미룸
	if (m_mode == MODE_VIDEO || m_catsDirty)
		return;
	m_catsDirty = true;
	PostMessage(WM_APP_REBUILD_CATS);
}

LRESULT CRuliTissueDlg::OnRebuildCategories(WPARAM, LPARAM)
{
	if (!m_catsDirty)
		return 0;

	RebuildCategories();
	return 0;
}

void CRuliTissueDlg::RebuildCategories()
{
	BuildMergeKeys();   // 분할 영상 합쳐 보기: 영상 수 셀 때 묶음 = 1편
	m_catsDirty = false;
	if (m_mode == MODE_VIDEO)
		return;
	if (m_mode == MODE_ACTOR)
	{
		RebuildActorGrid();   // 배우 보기는 분류 목록 대신 배우 격자
		return;
	}

	CString query;
	m_editSearch.GetWindowText(query);
	query.Trim();
	query.MakeLower();
	if (!IsCategoryListMode())
		query.Empty();   // 영상 보기 중에는 검색어가 영상용

	struct Entry { CString name; CString memo; int count = 0; bool fav = false; };
	std::map<CString, Entry> groups;   // 소문자 키 → 표시 이름/개수
	int none = 0;

	// 컬렉션: 목록의 컬렉션은 영상이 없어도 표시, 카드 이미지 = 처음 들어 있는 영상
	if (m_mode == MODE_COLLECTION)
	{
		for (const NamedInfo& n : m_lib.collectionInfos)
		{
			CString key = n.name;
			key.MakeLower();
			groups[key].name = n.name;
			groups[key].memo = n.memo;
			groups[key].fav = n.favorite;
		}
		m_collectionCover.clear();
		for (size_t i = 0; i < m_lib.items.size(); ++i)
			for (const CString& c : CVideoLibrary::SplitList(m_lib.items[i].collections))
			{
				CString key = c;
				key.MakeLower();
				if (m_collectionCover.find(key) == m_collectionCover.end())
					m_collectionCover[key] = static_cast<int>(i);
			}
	}
	// 스튜디오 / 태그 목록에 있으면 영상이 없어도 표시
	if (m_mode == MODE_STUDIO || m_mode == MODE_TAG)
	{
		for (const NamedInfo& n : m_lib.NamedList(m_mode == MODE_STUDIO ? LIST_STUDIO : LIST_TAG))
		{
			CString key = n.name;
			key.MakeLower();
			groups[key].name = n.name;
			if (m_mode == MODE_STUDIO)
				groups[key].memo = n.memo;   // 태그는 메모 없음
			groups[key].fav = (m_mode == MODE_TAG) && n.favorite;   // 태그 즐겨찾기
		}
	}

	// 제작사 탭 합계: 레이블 없는 영상은 지정한 제작사로, 레이블 영상은 그 레이블의 상위 제작사로 (하위 레이블 포함)
	//  → 영상 하나를 제작사 하나에만 셈 (등록되지 않았거나 상위가 없는 레이블이면 영상에 지정한 제작사로)
	auto studioKeyOf = [this](const VideoItem& v) -> CString
	{
		CString lb = v.label;
		lb.Trim();
		CString s;
		if (lb.IsEmpty())
			s = v.studio;
		else
		{
			const int li = m_lib.FindLabel(lb);
			if (li >= 0)
				s = m_lib.labelInfos[li].parent;
			s.Trim();
			if (s.IsEmpty())
				s = v.studio;
		}
		s.Trim();
		return s;
	};

	// 스튜디오 카드용: 스튜디오별 출연 배우 수 (하위 레이블 영상 포함 - 카드 합계와 같게)
	m_studioActorCounts.clear();
	if (m_mode == MODE_STUDIO)
		ComputeStudioLevels();   // 상위 · 하위 연결이 바뀌었을 수 있으니 목록을 만들 때마다 다시
	if (m_mode == MODE_STUDIO)
	{
		const std::map<CString, int> nameIndex = m_lib.ActorNameIndex();
		std::map<CString, std::set<CString>> actorsOf;
		for (const VideoItem& v : m_lib.items)
		{
			CString s = studioKeyOf(v);
			if (s.IsEmpty())
				continue;
			s.MakeLower();
			for (const CString& n : CVideoLibrary::SplitList(v.actors))
				actorsOf[s].insert(m_lib.ActorKeyOf(nameIndex, n));
		}
		for (const auto& kv : actorsOf)
			m_studioActorCounts[kv.first] = static_cast<int>(kv.second.size());
	}
	m_labelActorCounts.clear();
	std::map<CString, int> labelVideoCounts;   // 레이블(소문자) → 영상 수
	if (m_mode == MODE_STUDIO)
	{
		const std::map<CString, int> nameIndex = m_lib.ActorNameIndex();
		std::map<CString, std::set<CString>> actorsOf;
		std::set<CString> seenLabel;   // 분할 영상 합쳐 보기: 묶음 = 1편
		for (const VideoItem& v : m_lib.items)
		{
			CString l = v.label;
			l.Trim();
			if (l.IsEmpty())
				continue;
			l.MakeLower();
			if (CountOnce(seenLabel, static_cast<int>(&v - m_lib.items.data()), l))
				++labelVideoCounts[l];
			for (const CString& n : CVideoLibrary::SplitList(v.actors))
				actorsOf[l].insert(m_lib.ActorKeyOf(nameIndex, n));
		}
		for (const auto& kv : actorsOf)
			m_labelActorCounts[kv.first] = static_cast<int>(kv.second.size());
	}

	std::set<CString> seenWork;   // 분할 영상 합쳐 보기: 같은 묶음 파트는 항목마다 1편
	for (const VideoItem& v : m_lib.items)
	{
		const int vi = static_cast<int>(&v - m_lib.items.data());
		// 제작사 탭: 하위 레이블 영상도 상위 제작사 합계에 넣음 (studioKeyOf)
		if (m_mode == MODE_STUDIO)
		{
			const CString s = studioKeyOf(v);
			if (s.IsEmpty())
			{
				CString lb = v.label;
				if (lb.Trim().IsEmpty() && CountOnce(seenWork, vi, L"\x01"))
					++none;
				continue;
			}
			CString key = s;
			key.MakeLower();
			Entry& e = groups[key];
			if (e.name.IsEmpty())
				e.name = s;
			if (CountOnce(seenWork, vi, key))
				++e.count;
			continue;
		}
		const std::vector<CString> vals = GetCategoryValues(v, m_mode);
		if (vals.empty())
		{
			if (CountOnce(seenWork, vi, L"\x01"))
				++none;
			continue;
		}
		const bool countIt = true;
		std::set<CString> seen;
		for (const CString& n : vals)
		{
			CString key = n;
			key.MakeLower();
			if (!seen.insert(key).second)
				continue;
			Entry& e = groups[key];
			if (e.name.IsEmpty())
				e.name = n;
			if (countIt && CountOnce(seenWork, vi, key))
				++e.count;
		}
	}

	std::vector<Entry> sorted;
	sorted.reserve(groups.size());
	for (const auto& kv : groups)
	{
		if (!query.IsEmpty() && kv.first.Find(query) < 0)
			continue;
		sorted.push_back(kv.second);
	}

	// 제작사 · 태그 탭은 정렬 콤보(이름 / 영상수 + 오름·내림, 탭마다 따로)
	const bool byCount = (CatSortCol() == 1);
	const bool asc = CatSortAsc();
	std::sort(sorted.begin(), sorted.end(), [byCount, asc](const Entry& a, const Entry& b)
	{
		if (a.fav != b.fav)
			return a.fav;   // 즐겨찾기한 태그를 먼저
		if (byCount)
		{
			if (a.count != b.count)
				return asc ? (a.count < b.count) : (a.count > b.count);
			return ::StrCmpLogicalW(a.name, b.name) < 0;   // 같은 수면 이름 순
		}
		const int c = ::StrCmpLogicalW(a.name, b.name);
		return asc ? (c < 0) : (c > 0);
	});

	m_loadingCats = true;
	m_listCat.SetRedraw(FALSE);
	m_listCat.DeleteAllItems();
	m_catRows.clear();

	// 행을 모은 뒤 지금 페이지만 넣음 (페이지 나누기)
	struct PendingRow { CString label; int count; int kind; CString value; CString memo; };
	std::vector<PendingRow> allRows;
	auto addRow = [&allRows](const CString& label, int count, int kind, const CString& value, const CString& memo)
	{
		allRows.push_back({ label, count, kind, value, memo });
	};
	auto insertRow = [this](const CString& label, int count, int kind, const CString& value, const CString& memo)
	{
		const int row = m_listCat.InsertItem(m_listCat.GetItemCount(), label);
		CString c;
		c.Format(L"%d", count);
		m_listCat.SetItemText(row, 1, c);
		CString oneLine = memo;
		oneLine.Replace(L"\r\n", L" ");
		oneLine.Replace(L'\n', L' ');
		m_listCat.SetItemText(row, 2, oneLine);
		if (m_mode == MODE_STUDIO)
		{
			// 제작사 [리스트] 열: 상위 제작사 · 배우 수
			CString parent;
			if (kind == CAT_LABEL)
			{
				const int ln = m_lib.FindLabel(value);
				if (ln >= 0) parent = m_lib.labelInfos[ln].parent;
			}
			else if (kind == CAT_VALUE)
			{
				const int si = m_lib.FindNamed(LIST_STUDIO, value);
				if (si >= 0) parent = m_lib.studios[si].parent;
			}
			parent.Trim();
			m_listCat.SetItemText(row, CC_PARENT, parent);
			CString key = value;
			key.MakeLower();
			const std::map<CString, int>& actorCounts = (kind == CAT_LABEL) ? m_labelActorCounts : m_studioActorCounts;
			auto ita = actorCounts.find(key);
			CString a;
			a.Format(L"%d", (ita != actorCounts.end()) ? ita->second : 0);
			m_listCat.SetItemText(row, CC_ACTORS, a);
		}
		m_catRows.push_back({ kind, value });
	};

	// (전체)/(미지정) 항목은 표시하지 않음 — 실제 스튜디오/태그만
	(void)none;
	int restStart = INT_MAX;   // 제작사 탭: 상위 없는 레이블이 시작하는 행
	if (m_mode == MODE_STUDIO)
	{
		// 제작사 탭: 격자 = 제작사만 (상위 → 하위 순), 리스트 = 제작사 바로 뒤에 그 레이블, 상위가 없거나 제작사가 검색에서 빠진 레이블은 맨 뒤
		std::map<CString, std::vector<Entry>> labelsOf;   // 상위 제작사(소문자) → 레이블
		std::vector<Entry> restLabels;
		std::set<CString> shownStudios;
		for (const Entry& e : sorted)
		{
			CString k = e.name;
			k.MakeLower();
			shownStudios.insert(k);
		}
		for (const NamedInfo& lb : m_lib.labelInfos)
		{
			CString lk = lb.name, pk = lb.parent;
			lk.MakeLower();
			pk.MakeLower();
			const bool parentExists = m_lib.FindNamed(LIST_STUDIO, lb.parent) >= 0;
			if (!query.IsEmpty() && lk.Find(query) < 0 && !(parentExists && shownStudios.count(pk)))
				continue;
			Entry e;
			e.name = lb.name;
			e.memo = lb.memo;
			auto it = labelVideoCounts.find(lk);
			e.count = (it != labelVideoCounts.end()) ? it->second : 0;
			if (parentExists && shownStudios.count(pk))
				labelsOf[pk].push_back(e);
			else
				restLabels.push_back(e);
		}
		auto cmp = [byCount, asc](const Entry& a, const Entry& b)   // 레이블도 제작사와 같은 기준 · 방향
		{
			if (byCount)
			{
				if (a.count != b.count)
					return asc ? (a.count < b.count) : (a.count > b.count);
				return ::StrCmpLogicalW(a.name, b.name) < 0;
			}
			const int c = ::StrCmpLogicalW(a.name, b.name);
			return asc ? (c < 0) : (c > 0);
		};
		// 제작사 순서: [리스트] 보기만 상위 → 중위 → 하위 (상위 제작사 바로 뒤에 그 하위 제작사들, 여러 단계) - 형제끼리는 정렬 콤보 순서
		//  상위 제작사가 검색 등으로 목록에 없으면 그 제작사가 맨 위 단계
		//  [격자] 보기는 상위 · 하위를 묶지 않고 정렬 콤보 순서 그대로 (묶으면 조건 · 필터 · 정렬 결과가 섞여 보였음)
		const bool groupByParent = StudioListView();
		std::map<CString, size_t> indexOf;   // 제작사(소문자) → sorted 번호
		for (size_t i = 0; i < sorted.size(); ++i)
		{
			CString k = sorted[i].name;
			k.MakeLower();
			indexOf[k] = i;
		}
		std::map<size_t, std::vector<size_t>> kidsOf;   // sorted 번호 → 하위 제작사 sorted 번호 (sorted 순서)
		std::vector<size_t> roots;
		for (size_t i = 0; i < sorted.size(); ++i)
		{
			const int si = m_lib.FindNamed(LIST_STUDIO, sorted[i].name);
			CString pk = si >= 0 ? m_lib.studios[si].parent : CString();
			pk.Trim();
			pk.MakeLower();
			auto pit = (pk.IsEmpty() || !groupByParent) ? indexOf.end() : indexOf.find(pk);
			if (pit != indexOf.end() && pit->second != i)
				kidsOf[pit->second].push_back(i);
			else
				roots.push_back(i);
		}
		std::vector<size_t> order;
		std::vector<bool> visited(sorted.size(), false);
		std::function<void(size_t)> visit = [&](size_t i)
		{
			if (visited[i])
				return;   // 순환 연결 방지
			visited[i] = true;
			order.push_back(i);
			auto kit = kidsOf.find(i);
			if (kit != kidsOf.end())
				for (size_t c : kit->second)
					visit(c);
		};
		for (size_t r : roots)
			visit(r);
		for (size_t i = 0; i < sorted.size(); ++i)   // 순환으로 닿지 않은 제작사
			visit(i);

		// 격자 보기: 제작사만 / 리스트 보기: 줄마다 제작사 + 그 레이블
		const bool withLabels = StudioListView();
		for (size_t oi : order)
		{
			const Entry& e = sorted[oi];
			addRow(e.name, e.count, CAT_VALUE, e.name, e.memo);
			if (!withLabels)
				continue;
			CString k = e.name;
			k.MakeLower();
			auto it = labelsOf.find(k);
			if (it == labelsOf.end())
				continue;
			std::sort(it->second.begin(), it->second.end(), cmp);
			for (const Entry& l : it->second)
				addRow(l.name, l.count, CAT_LABEL, l.name, l.memo);
		}
		restStart = static_cast<int>(allRows.size());   // 리스트 보기: 상위 없는 레이블은 한 묶음으로 이어서
		if (withLabels)
		{
			std::sort(restLabels.begin(), restLabels.end(), cmp);
			for (const Entry& l : restLabels)
				addRow(l.name, l.count, CAT_LABEL, l.name, l.memo);
		}
	}
	else
	{
		for (const Entry& e : sorted)
			addRow(e.name, e.count, CAT_VALUE, e.name, e.memo);
	}
	m_totalCat = static_cast<int>(allRows.size());
	{
		int first = 0, last = 0;
		SlicePage(m_pageCat, m_totalCat, first, last);
		for (int i = first; i < last; ++i)
			insertRow(allRows[i].label, allRows[i].count, allRows[i].kind, allRows[i].value, allRows[i].memo);

		// 제작사 [리스트] 보기는 목록 컨트롤(스프레드시트)로 보임 → 격자 줄 배치는 쓰지 않음
		(void)restStart;
		m_catGrid.SetLines(std::vector<GridLine>());
	}

	// 이전 선택 복원 (선택은 오른쪽 정보 표시용이며 영상 필터와는 별개)
	int sel = -1;
	for (size_t i = 0; i < m_catRows.size(); ++i)
	{
		const CatRow& r = m_catRows[i];
		if (r.kind == m_catSelKind &&
			((m_catSelKind != CAT_VALUE && m_catSelKind != CAT_LABEL) || r.value.CompareNoCase(m_catSelValue) == 0))
		{
			sel = static_cast<int>(i);
			break;
		}
	}
	if (sel >= 0)
	{
		m_listCat.SetItemState(sel, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
		m_listCat.EnsureVisible(sel, FALSE);
	}

	m_listCat.SetRedraw(TRUE);
	m_listCat.Invalidate();
	m_loadingCats = false;
	if (StudioListView())
	{
		UpdateCatSortArrows();
		AutoSizeCatListColumns();   // 세로 스크롤바가 생기거나 없어지면 폭이 바뀜
	}

	m_catGrid.Refresh();
	if (sel >= 0)
		m_catGrid.OnSelectionChanged();
	RebuildStudioTree();   // 제작사 [계층]: 같은 목록(검색 · 조건 · 정렬)으로 트리

	if (IsCategoryListMode())
	{
		UpdateStatus();
		UpdatePager();
	}
}

void CRuliTissueDlg::OnLvnCatItemChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMLISTVIEW* p = reinterpret_cast<NMLISTVIEW*>(pNMHDR);
	*pResult = 0;
	if (m_loadingCats)
		return;

	if ((p->uChanged & LVIF_STATE) &&
		(p->uNewState & LVIS_SELECTED) && !(p->uOldState & LVIS_SELECTED) &&
		p->iItem >= 0 && p->iItem < static_cast<int>(m_catRows.size()))
	{
		const CatRow& r = m_catRows[p->iItem];
		m_catSelKind = r.kind;
		m_catSelValue = r.value;
		ShowNamedInfo(p->iItem);   // 오른쪽에 이미지/정보 (영상은 더블클릭하면 표시)
		if (StudioTreeActive() && m_studioTree.GetSafeHwnd())
			m_studioTree.SetSelectedRow(p->iItem);
	}
	if (p->uChanged & LVIF_STATE)
		m_catGrid.Invalidate(FALSE);
}

void CRuliTissueDlg::OnLvnCatKeyDown(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMLVKEYDOWN* k = reinterpret_cast<NMLVKEYDOWN*>(pNMHDR);
	HandleCatKey(k->wVKey);
	*pResult = 0;
}

void CRuliTissueDlg::HandleCatKey(UINT vk)
{
	switch (vk)
	{
	case VK_SPACE: OnActorShowVideos(); break;
	case VK_F2:    OnActorEdit(); break;
	case VK_F5:    OnBnClickedRefresh(); break;
	case VK_DELETE:
		if (m_mode == MODE_COLLECTION || m_mode == MODE_TAG || m_mode == MODE_STUDIO)
			OnCatDelete();   // 컬렉션 · 태그 삭제 (선택한 카드가 체크되어 있으면 체크한 항목 모두 - 제작사는 체크했을 때만)
		break;
	case 'A':
		if ((::GetKeyState(VK_CONTROL) & 0x8000) && CheckAllCount() > 0)
			OnCheckAll();   // Ctrl+A: 제작사 · 태그 · 컬렉션 카드 모두 체크 (제작사 [계층] 보기 포함)
		break;
	case 'F':
		if (::GetKeyState(VK_CONTROL) & 0x8000)
		{
			m_editSearch.SetFocus();
			m_editSearch.SetSel(0, -1);
		}
		break;
	}
}

int CRuliTissueDlg::GetNamedThumbIndex(int kind, const CString& name)
{
	const int idx = m_lib.FindNamed(kind, name);
	if (idx < 0)
		return 0;
	const NamedInfo& n = m_lib.NamedList(kind)[idx];
	if (n.image.IsEmpty())
		return 0;

	CString key;
	key.Format(L"named%d:%s|%s", kind, static_cast<LPCWSTR>(n.name), static_cast<LPCWSTR>(n.image));
	key.MakeLower();
	auto it = m_thumbIndex.find(key);
	if (it != m_thumbIndex.end())
		return it->second;

	int image = 0;
	CImage src;
	if (::PathFileExistsW(n.image) && LoadImageFile(src, n.image))
		image = AddThumbnail(&src, nullptr);
	m_thumbIndex[key] = image;
	return image;
}

int CRuliTissueDlg::CatGridOwner::GridGetCount()
{
	if (dlg->StudioTreeActive() || dlg->StudioListView())
		return 0;   // 제작사 [계층] · [리스트] 보기: 카드 없이 도구줄 + 트리 / 목록 컨트롤만
	return static_cast<int>(dlg->m_catRows.size());
}

int CRuliTissueDlg::CatGridOwner::GridGetSel()
{
	return dlg->m_listCat.GetNextItem(-1, LVNI_SELECTED);
}

void CRuliTissueDlg::CatGridOwner::GridSetSel(int row)
{
	if (row < 0 || row >= static_cast<int>(dlg->m_catRows.size()))
		return;
	// 선택은 (숨겨진) 분류 목록이 관리 → 기존 선택 처리(오른쪽 정보 표시) 그대로 사용
	dlg->m_listCat.SetItemState(row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
	dlg->m_listCat.EnsureVisible(row, FALSE);
	dlg->m_catGrid.OnSelectionChanged();
	if (dlg->StudioTreeActive() && dlg->m_studioTree.GetSafeHwnd())
		dlg->m_studioTree.SetSelectedRow(row);
}

void CRuliTissueDlg::CatGridOwner::GridGetItem(int row, int& image, CString& name, CString& line2, CString& line3)
{
	image = 0;
	if (row < 0 || row >= static_cast<int>(dlg->m_catRows.size()))
		return;
	const CatRow& r = dlg->m_catRows[row];
	name = dlg->m_listCat.GetItemText(row, 0);
	line2 = L"영상 " + dlg->m_listCat.GetItemText(row, 1) + L"편";
	line3 = dlg->m_listCat.GetItemText(row, 2);   // 메모
	if (r.kind == CAT_VALUE && dlg->m_mode == MODE_STUDIO)
		image = dlg->GetNamedThumbIndex(LIST_STUDIO, r.value);   // 태그는 이미지 없음
}

void CRuliTissueDlg::CatGridOwner::GridActivate(int row)
{
	dlg->DrillIntoCategory(row);
}

void CRuliTissueDlg::CatGridOwner::GridKey(UINT vk)
{
	dlg->HandleCatKey(vk);
}

void CRuliTissueDlg::OnLvnCatColumnClick(NMHDR* pNMHDR, LRESULT* pResult)
{
	NMLISTVIEW* p = reinterpret_cast<NMLISTVIEW*>(pNMHDR);
	const bool byCount = (p->iSubItem == CC_COUNT);   // 영상 수 열: 많은 순, 그 외: 가나다순
	if (StudioListView() && (CatSortCol() == 1) == byCount)
		CatSortAsc() = !CatSortAsc();   // 제작사 [리스트]: 지금 정렬 중인 열을 다시 누르면 방향만 바꿈
	else
	{
		CatSortCol() = byCount ? 1 : 0;   // 정렬 콤보와 같은 값으로
		CatSortAsc() = !byCount;
	}
	m_catSortByCount = byCount;
	UpdateSortUI();
	RebuildCategories();
	*pResult = 0;
}

void CRuliTissueDlg::OnNmDblclkCategory(NMHDR* pNMHDR, LRESULT* pResult)
{
	// 스튜디오/태그 목록에서 항목을 더블클릭하면 해당 영상 목록으로
	NMITEMACTIVATE* p = reinterpret_cast<NMITEMACTIVATE*>(pNMHDR);
	*pResult = 0;
	if (IsCategoryListMode() && p->iItem >= 0 && p->iItem < static_cast<int>(m_catRows.size()))
		DrillIntoCategory(p->iItem);
}

void CRuliTissueDlg::OnManageStudios()
{
	CString select;
	if (m_mode == MODE_STUDIO && (m_catKind == CAT_VALUE || m_catKind == CAT_LABEL) && !m_drill.IsEmpty())
		select = m_catValue;
	else if (m_mode == MODE_STUDIO && (m_catSelKind == CAT_VALUE || m_catSelKind == CAT_LABEL))
		select = m_catSelValue;   // 레이블이면 관리 창에서도 그 레이블 선택
	else if (m_curItem >= 0)
		select = m_lib.items[m_curItem].studio;
	OpenListManager(LIST_STUDIO, select);
}

void CRuliTissueDlg::OnManageTags()
{
	CString select;
	if (m_mode == MODE_TAG && m_catKind == CAT_VALUE && !m_drill.IsEmpty())
		select = m_catValue;
	else if (m_mode == MODE_TAG && m_catSelKind == CAT_VALUE)
		select = m_catSelValue;
	OpenListManager(LIST_TAG, select);
}

void CRuliTissueDlg::DrillIntoCategory(int row)
{
	if (row < 0 || row >= static_cast<int>(m_catRows.size()))
		return;
	const CatRow r = m_catRows[row];   // 복사 (목록이 다시 만들어질 수 있음)
	const CString label = m_listCat.GetItemText(row, 0);
	const CString count = m_listCat.GetItemText(row, 1);
	const CString kindName = (m_mode == MODE_STUDIO) ? L"제작사" : (m_mode == MODE_COLLECTION ? L"컬렉션" : L"태그");
	const CString itemKind = (r.kind == CAT_LABEL) ? CString(L"레이블") : kindName;

	CommitDetails();
	m_catSelKind = r.kind;
	m_catSelValue = r.value;
	m_drill = label;
	m_pageDrill = 0;   // 영상 목록은 첫 페이지부터
	if (m_mode == MODE_STUDIO)
	{
		// 제작사 영상 화면: 정렬 · 별점 · 페이지당 개수 · 확대 단계는 따로 저장한 값
		EnterActorDrillFilters(2);
		m_zoomSlider.SetPos(m_zoom[ZoomSlot()]);
		SetupActorCards();
	}
	else
		SetupActorCards();   // 태그 · 컬렉션 영상 화면: 영상 격자 칸 크기 ([세로] 격자면 세로 카드)
	m_catKind = r.kind;
	m_catValue = r.value;
	m_namedActors = false;   // 제작사 영상 화면: 배우 카드 띠는 고른 영상의 출연 배우 (목록으로 돌아가면 ShowNamedInfo 가 다시 정함)

	// 목록 검색어는 보관하고, 영상은 검색어 없이 전부 표시
	m_editSearch.GetWindowText(m_savedSearch);
	m_editSearch.SetWindowText(L"");   // EN_CHANGE → ApplyFilter

	SetDlgItemText(IDC_STATIC_ACTOR_TITLE, itemKind + L": " + label + L"  (영상 " + count + L"편)");
	SetDlgItemText(IDC_BTN_ACTOR_BACK, L"◀ " + kindName + L" 목록");
	m_drillCount = count;
	UpdateCollectionHeader();   // 컬렉션 · 제작사 · 레이블: 위쪽 커버(로고) · 제목 · 메모

	ShowDetails(-1);
	UpdateLeftPane();
	ApplyFilter();
	m_grid.ScrollToTop();   // 카드로 들어가면 영상 목록은 맨 위부터
	m_grid.SetFocus();
}

void CRuliTissueDlg::ShowNamedInfo(int row)
{
	// 오른쪽 패널: 스튜디오/태그 이미지와 정보 (동영상 편집 칸은 비활성)
	CommitDetails();
	ShowDetails(-1);
	const CString kindName = (m_mode == MODE_STUDIO) ? L"제작사" : (m_mode == MODE_COLLECTION ? L"컬렉션" : L"태그");
	// 제작사 / 레이블을 고르면 메모 칸
	{
		int mk = 0;
		CString mn;
		if (m_mode == MODE_STUDIO && row >= 0 && row < static_cast<int>(m_catRows.size()))
		{
			if (m_catRows[row].kind == CAT_VALUE)      { mk = 1; mn = m_catRows[row].value; }
			else if (m_catRows[row].kind == CAT_LABEL) { mk = 2; mn = m_catRows[row].value; }
		}
		SetNamedMemoTarget(mk, mn);
		// 링크 줄 (제작사 / 레이블 링크)
		std::vector<CString> urls;
		if (mk == 1)
		{
			const int si = m_lib.FindNamed(LIST_STUDIO, mn);
			if (si >= 0) urls = CVideoLibrary::SplitUrls(m_lib.studios[si].urls);
		}
		else if (mk == 2)
		{
			const int li = m_lib.FindLabel(mn);
			if (li >= 0) urls = CVideoLibrary::SplitUrls(m_lib.labelInfos[li].urls);
		}
		const bool hadLinks = m_namedLinks.HasUrls();
		m_namedLinks.SetUrls(urls);
		if (hadLinks != m_namedLinks.HasUrls() && m_layoutReady)
		{
			CRect client;
			GetClientRect(&client);
			LayoutControls(client.Width(), client.Height());
		}
	}
	// 제작사를 고르면 하위 레이블 카드, 레이블을 고르면 상위 제작사 카드 (그 외는 숨김)
	{
		const bool valid = (m_mode == MODE_STUDIO && row >= 0 && row < static_cast<int>(m_catRows.size()));
		UpdateLabelStrip((valid && m_catRows[row].kind == CAT_VALUE) ? m_catRows[row].value : CString(),
			(valid && m_catRows[row].kind == CAT_LABEL) ? m_catRows[row].value : CString());
		// 제작사 · 레이블: 맨 아래 출연 배우 카드 (하위 레이블이 있는 제작사도 레이블 카드 아래에 표시)
		int ak = 0;
		if (valid && m_catRows[row].kind == CAT_LABEL)
			ak = 2;
		else if (valid && m_catRows[row].kind == CAT_VALUE)
			ak = 1;
		UpdateNamedActorStrip(ak, ak ? m_catRows[row].value : CString());
	}
	if (row < 0 || row >= static_cast<int>(m_catRows.size()))
	{
		m_staticName.SetWindowText(L"(선택된 " + kindName + L" 없음)");
		m_preview.SetPlaceholder(kindName + L"을(를) 선택하세요.\n더블클릭하면 해당 영상 목록이 표시됩니다.");
		return;
	}

	const CatRow& r = m_catRows[row];
	const CString count = m_listCat.GetItemText(row, 1);
	if (r.kind == CAT_LABEL)
	{
		// 레이블: "레이블: 이름  (서브이름)" + 상위 제작사 · 메모, 레이블 이미지
		const int li = m_lib.FindLabel(r.value);
		CString subName, info = L"영상 " + count + L"편", image;
		if (li >= 0)
		{
			const NamedInfo& lb = m_lib.labelInfos[li];
			image = lb.image;
			for (const CString& sub : CVideoLibrary::SplitLines(lb.subName))
			{
				if (!subName.IsEmpty()) subName += L" / ";
				subName += sub;
			}
			// 상위 제작사 · 메모는 정보 줄에 표시하지 않음 (메모는 아래 메모 칸에)
		}
		m_staticName.SetWindowText(L"레이블: " + r.value + (subName.IsEmpty() ? CString() : L"  (" + subName + L")"));
		m_nameRichPrefix = L"레이블: ";
		m_nameRichName = r.value;
		m_nameRichSub = subName;
		SetNameRich(true);
		m_staticImage.SetWindowText(info);
		m_preview.Clear();
		if (!image.IsEmpty() && ::PathFileExistsW(image))
			m_preview.SetImageFile(image);
		else
			m_preview.SetPlaceholder(L"이미지 없음\n\n[목록 관리]에서 이미지를 지정할 수 있습니다.");
		return;
	}
	if (r.kind != CAT_VALUE)
	{
		m_staticName.SetWindowText(m_listCat.GetItemText(row, 0));
		m_staticImage.SetWindowText(L"영상 " + count + L"편");
		m_preview.SetPlaceholder(L"더블클릭하면 해당 영상 목록이 표시됩니다.");
		return;
	}

	CString info = L"영상 " + count + L"편";
	const int idx = m_lib.FindNamed(NamedKind(), r.value);
	CString image;
	CString title = kindName + L": " + r.value;
	CString subName;
	if (idx >= 0)
	{
		const NamedInfo& n = m_lib.NamedList(NamedKind())[idx];
		image = n.image;
		if (NamedKind() == LIST_STUDIO)
		{
			for (const CString& sub : CVideoLibrary::SplitLines(n.subName))   // 표시: "에스원 / S1"
			{
				if (!subName.IsEmpty()) subName += L" / ";
				subName += sub;
			}
		}
		if (NamedKind() == LIST_STUDIO && !m_lib.LabelsOf(n.name).empty() && m_mode != MODE_STUDIO)   // 제작사 탭은 아래 레이블 카드로 대신
		{
			// 레이블: 이름(영상 수) / ...   예) 레이블: S1(120) / S1 NO.1 STYLE(8)
			CString lbText;
			for (const CString& l : m_lib.LabelNamesOf(n.name))
			{
				int cnt = 0;
				for (const VideoItem& v : m_lib.items)
					if (v.label.CompareNoCase(l) == 0 && v.studio.CompareNoCase(n.name) == 0)
						++cnt;
				CString one;
				one.Format(L"%s(%d)", static_cast<LPCWSTR>(l), cnt);
				if (!lbText.IsEmpty()) lbText += L" / ";
				lbText += one;
			}
			info += L" · 레이블: " + lbText;
		}
		if (NamedKind() == LIST_STUDIO)
		{
			// 상위 제작사 (가장 위부터 "A › B") · 바로 아래 하위 제작사
			const std::vector<CString> chain = m_lib.StudioParentChain(n.name);
			if (!chain.empty())
			{
				CString s;
				for (size_t k = chain.size(); k-- > 0;)
				{
					s += chain[k];
					if (k > 0)
						s += L" › ";
				}
				info += L" · 상위: " + s;
			}
			const std::vector<int> kids = m_lib.ChildStudiosOf(n.name);
			if (!kids.empty())
			{
				CString s;
				for (int k : kids)
				{
					if (!s.IsEmpty())
						s += L", ";
					s += m_lib.studios[k].name;
				}
				info += L" · 하위 제작사: " + s;
			}
		}
		if (NamedKind() == LIST_STUDIO && !n.memo.IsEmpty() && m_mode != MODE_STUDIO)   // 태그는 메모 없음, 제작사 탭은 아래 메모 칸에
		{
			CString memo = n.memo;
			memo.Replace(L"\r\n", L" ");
			memo.Replace(L'\n', L' ');
			info += L" · " + memo;
		}
	}
	m_staticName.SetWindowText(title + (subName.IsEmpty() ? CString() : L"  (" + subName + L")"));
	if (m_mode == MODE_STUDIO)
	{
		// 스튜디오: 이름은 굵게, 서브이름은 회색  예) 스튜디오: S1 NO.1 STYLE  (에스원, S1)
		m_nameRichPrefix = kindName + L": ";
		m_nameRichName = r.value;
		m_nameRichSub = subName;
		SetNameRich(true);
	}
	m_staticImage.SetWindowText(info);

	m_preview.Clear();
	if (m_mode == MODE_TAG)
		m_preview.SetPlaceholder(L"# " + r.value + L"\n\n영상 " + count + L"편\n더블클릭하면 해당 영상 목록이 표시됩니다.");
	else if (!image.IsEmpty() && ::PathFileExistsW(image))
		m_preview.SetImageFile(image);
	else
		m_preview.SetPlaceholder(L"이미지 없음\n\n[목록 관리]에서 이미지를 지정할 수 있습니다.");
}

bool CRuliTissueDlg::CatGridOwner::GridClick(int row, const CRect& card, CPoint pt)
{
	const int part = GridHitPart(row, card, pt);
	if (part == 2)
	{
		dlg->ToggleCatCheck(row);   // 왼쪽 위 체크 칸 (제작사 · 태그 · 컬렉션 카드)
		return true;
	}
	if (part != 1)
		return false;
	if (dlg->m_mode == MODE_COLLECTION)
		dlg->ToggleCollectionFavorite(dlg->m_catRows[row].value);
	else
		dlg->ToggleTagFavorite(dlg->m_catRows[row].value);
	return true;
}

int CRuliTissueDlg::CatGridOwner::GridHitPart(int row, const CRect& card, CPoint pt)
{
	if (row < 0 || row >= static_cast<int>(dlg->m_catRows.size()))
		return 0;
	if (dlg->TagLikeMode())
	{
		CRect heart = dlg->ActorHeartRect(card);   // 배우 카드와 같은 자리/크기
		heart.InflateRect(3, 3);
		if (heart.PtInRect(pt))
			return 1;
	}
	if (dlg->CatChecksEnabled() && dlg->m_catRows[row].kind != CAT_ALL && dlg->m_catRows[row].kind != CAT_NONE)
	{
		if (CheckKeyDown())
			return 2;   // Ctrl + 클릭 = 카드 어디를 눌러도 체크
		CRect check = dlg->ActorCheckRect(card);   // 배우 카드와 같은 왼쪽 위 체크 칸
		check.InflateRect(3, 3);
		if (check.PtInRect(pt))
			return 2;
	}
	return 0;
}

bool CRuliTissueDlg::CatGridOwner::GridDblClick(int row, const CRect& card, CPoint pt)
{
	// 체크 칸을 빠르게 두 번 누름: 두 번째 클릭도 체크 전환 (영상 화면으로 들어가지 않음)
	if (GridHitPart(row, card, pt) != 2)
		return false;
	dlg->ToggleCatCheck(row);
	return true;
}

CString CRuliTissueDlg::CatCheckKey(int kind, const CString& value)
{
	CString key = value;
	key.MakeLower();
	CString out;
	out.Format(L"%d|%s", kind, static_cast<LPCWSTR>(key));
	return out;
}

bool CRuliTissueDlg::IsCatChecked(int kind, const CString& value) const
{
	if (m_mode < 0 || m_mode >= MODE_COUNT || m_catChecked[m_mode].empty())
		return false;
	return m_catChecked[m_mode].count(CatCheckKey(kind, value)) > 0;
}

void CRuliTissueDlg::ToggleCatCheck(int row)
{
	if (!CatChecksEnabled() || row < 0 || row >= static_cast<int>(m_catRows.size()))
		return;
	const CatRow& r = m_catRows[row];
	if (r.kind != CAT_VALUE && r.kind != CAT_LABEL)
		return;
	std::set<CString>& set = m_catChecked[m_mode];
	const CString key = CatCheckKey(r.kind, r.value);
	if (!set.erase(key))
		set.insert(key);
	CRect tile;
	if (m_catGrid.GetTileRect(row, tile))
		m_catGrid.InvalidateRect(&tile, FALSE);
	if (StudioTreeActive() && m_studioTree.GetSafeHwnd())
		m_studioTree.InvalidateRow(row);   // [계층] 노드
}

std::vector<CRuliTissueDlg::CatRow> CRuliTissueDlg::CheckedCatRows() const
{
	std::vector<CatRow> out;
	if (m_mode < 0 || m_mode >= MODE_COUNT || m_catChecked[m_mode].empty())
		return out;
	std::set<CString> seen;
	for (const CatRow& r : m_catRows)
	{
		if ((r.kind != CAT_VALUE && r.kind != CAT_LABEL) || !IsCatChecked(r.kind, r.value))
			continue;
		if (seen.insert(CatCheckKey(r.kind, r.value)).second)
			out.push_back(r);
	}
	return out;
}

void CRuliTissueDlg::OnCatDeleteChecked()
{
	// 제작사 · 태그 · 컬렉션 탭: 체크한 항목을 모두 삭제 (영상 파일은 그대로)
	//  제작사: 영상의 제작사 · 레이블도 비우고 그 제작사의 레이블도 삭제 / 레이블: 영상의 레이블을 비움
	//  태그: 영상에서도 빠짐 / 컬렉션: 들어 있던 영상은 컬렉션에서만 빠짐
	if (!CatChecksEnabled())
		return;
	const std::vector<CatRow> rows = CheckedCatRows();
	if (rows.empty())
		return;
	const wchar_t* kindName = (m_mode == MODE_TAG) ? L"태그" : (m_mode == MODE_COLLECTION ? L"컬렉션" : L"제작사");
	int links = 0, labelsOfStudios = 0;
	if (m_mode == MODE_TAG)
	{
		const std::map<CString, int> counts = m_lib.CountNamed(LIST_TAG);
		for (const CatRow& r : rows)
		{
			CString key = r.value;
			key.MakeLower();
			auto it = counts.find(key);
			if (it != counts.end())
				links += it->second;
		}
	}
	else if (m_mode == MODE_COLLECTION)
	{
		for (const CatRow& r : rows)
			for (const VideoItem& v : m_lib.items)
				if (m_lib.InCollection(v, r.value))
					++links;
	}
	else
	{
		for (const CatRow& r : rows)
		{
			for (const VideoItem& v : m_lib.items)
			{
				CString s = (r.kind == CAT_LABEL) ? v.label : v.studio;
				s.Trim();
				if (!s.IsEmpty() && s.CompareNoCase(r.value) == 0)
					++links;
			}
			if (r.kind == CAT_VALUE)
				labelsOfStudios += static_cast<int>(m_lib.LabelsOf(r.value).size());
		}
	}
	CString msg;
	msg.Format(L"체크한 %s %d개를 삭제할까요?\n\n", kindName, static_cast<int>(rows.size()));
	for (size_t k = 0; k < rows.size() && k < 15; ++k)
		msg += L"  " + rows[k].value + (rows[k].kind == CAT_LABEL && m_mode == MODE_STUDIO ? CString(L"  (레이블)") : CString()) + L"\n";
	if (rows.size() > 15)
	{
		CString more;
		more.Format(L"  … 외 %d개\n", static_cast<int>(rows.size() - 15));
		msg += more;
	}
	if (links > 0)
	{
		CString v;
		if (m_mode == MODE_COLLECTION)
			v.Format(L"\n들어 있는 영상(연결 %d건)은 컬렉션에서만 빠집니다 (영상 파일 · 정보는 그대로).", links);
		else
			v.Format(L"\n연결된 동영상(연결 %d건)에서도 빠집니다.", links);
		msg += v;
	}
	if (labelsOfStudios > 0)
	{
		CString v;
		v.Format(L"\n체크한 제작사의 레이블 %d개도 함께 삭제됩니다.", labelsOfStudios);
		msg += v;
	}
	if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
		return;

	CommitDetails();
	for (const CatRow& r : rows)
	{
		if (m_mode == MODE_TAG)
		{
			m_lib.RemoveNamedFromVideos(LIST_TAG, r.value);
			const int n = m_lib.FindNamed(LIST_TAG, r.value);
			if (n >= 0)
				m_lib.tagInfos.erase(m_lib.tagInfos.begin() + n);
		}
		else if (m_mode == MODE_COLLECTION)
			m_lib.DeleteCollection(r.value);
		else if (r.kind == CAT_LABEL)
		{
			const int li = m_lib.FindLabel(r.value);   // 위에서 상위 제작사를 지우며 이미 지워졌을 수 있음
			if (li >= 0)
				m_lib.RemoveLabel(li);
			else
				for (VideoItem& v : m_lib.items)
					if (!v.label.IsEmpty() && v.label.CompareNoCase(r.value) == 0)
						v.label.Empty();
		}
		else
		{
			m_lib.RemoveNamedFromVideos(LIST_STUDIO, r.value);   // 영상의 제작사 · 레이블 + 그 제작사의 레이블
			const int n = m_lib.FindNamed(LIST_STUDIO, r.value);
			if (n >= 0)
				m_lib.studios.erase(m_lib.studios.begin() + n);
		}
	}
	m_catChecked[m_mode].clear();
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);

	m_catSelKind = -1;
	m_catSelValue.Empty();
	m_catsDirty = true;   // 다른 탭의 개수도 다시 계산
	RebuildCategories();
	ApplyFilter();        // 영상의 제작사 · 태그 · 컬렉션이 바뀜
	UpdateStatus();
}

void CRuliTissueDlg::OnCatUncheckAll()
{
	if (m_mode >= 0 && m_mode < MODE_COUNT)
		m_catChecked[m_mode].clear();
	if (m_catGrid.GetSafeHwnd())
		m_catGrid.Invalidate(FALSE);
}

CString CRuliTissueDlg::CatGridOwner::GridTipText(int row, const CRect& /*card*/, CPoint /*pt*/)
{
	// 컬렉션 카드에 마우스를 올리면 제목 + 메모
	if (dlg->m_mode != MODE_COLLECTION || row < 0 || row >= static_cast<int>(dlg->m_catRows.size()))
		return CString();
	const int ci = dlg->m_lib.FindCollection(dlg->m_catRows[row].value);
	if (ci < 0 || dlg->m_lib.collectionInfos[ci].memo.IsEmpty())
		return CString();
	CString memo = dlg->m_lib.collectionInfos[ci].memo;
	memo.Replace(L"\n", L"\r\n");
	return dlg->m_lib.collectionInfos[ci].name + L"\r\n\r\n" + memo;
}

bool CRuliTissueDlg::IsTagFavorite(const CString& tag) const
{
	const int n = m_lib.FindNamed(LIST_TAG, tag);
	return n >= 0 && m_lib.tagInfos[n].favorite;
}

void CRuliTissueDlg::OnCatDelete()
{
	// 선택한 카드가 체크되어 있으면 체크한 항목 모두 삭제 (메뉴 "삭제(건수)" 와 같음)
	if (CatChecksEnabled() && (m_catSelKind == CAT_VALUE || m_catSelKind == CAT_LABEL) && !m_catSelValue.IsEmpty()
		&& IsCatChecked(m_catSelKind, m_catSelValue))
	{
		OnCatDeleteChecked();
		return;
	}
	// 컬렉션 탭: 선택한 컬렉션 삭제 (영상은 컬렉션에서만 빠짐, 파일 · 정보는 그대로)
	if (m_mode == MODE_COLLECTION && m_catSelKind == CAT_VALUE && !m_catSelValue.IsEmpty())
	{
		const CString name = m_catSelValue;
		int count = 0;
		for (const VideoItem& v : m_lib.items)
			if (m_lib.InCollection(v, name))
				++count;
		CString msg;
		msg.Format(L"컬렉션 '%s'을(를) 삭제할까요?\n\n들어 있는 영상 %d개는 컬렉션에서만 빠집니다 (영상 파일 · 정보는 그대로).",
			static_cast<LPCWSTR>(name), count);
		if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
			return;
		m_lib.DeleteCollection(name);
		m_lib.Save();
		m_catSelKind = -1;
		m_catSelValue.Empty();
		RebuildCategories();
		UpdateStatus();
		return;
	}
	// 태그 탭: 선택한 태그를 목록과 영상에서 삭제 (영상 파일은 그대로)
	if (m_mode != MODE_TAG || m_catSelKind != CAT_VALUE || m_catSelValue.IsEmpty())
		return;
	const CString tag = m_catSelValue;
	const std::map<CString, int> counts = m_lib.CountNamed(LIST_TAG);
	CString key = tag;
	key.MakeLower();
	auto it = counts.find(key);
	const int count = (it != counts.end()) ? it->second : 0;

	CString msg;
	if (count > 0)
		msg.Format(L"태그 '%s'을(를) 삭제할까요?\n\n연결된 동영상 %d개에서도 빠집니다.", static_cast<LPCWSTR>(tag), count);
	else
		msg.Format(L"태그 '%s'을(를) 삭제할까요?", static_cast<LPCWSTR>(tag));
	if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
		return;

	m_lib.RemoveNamedFromVideos(LIST_TAG, tag);
	const int n = m_lib.FindNamed(LIST_TAG, tag);
	if (n >= 0)
		m_lib.tagInfos.erase(m_lib.tagInfos.begin() + n);
	m_lib.Save();

	m_catSelKind = -1;
	m_catSelValue.Empty();
	RebuildCategories();
	UpdateStatus();
}

bool CRuliTissueDlg::ShowCatCheckedMenu(int row, CPoint point)
{
	if (!CatChecksEnabled() || row < 0 || row >= static_cast<int>(m_catRows.size()) || !IsCatChecked(m_catRows[row].kind, m_catRows[row].value))
		return false;
	CMenu menu;
	menu.CreatePopupMenu();
	const std::vector<CatRow> checked = CheckedCatRows();
	if (m_mode == MODE_STUDIO)
	{
		// 제작사 병합: 오른쪽 클릭한 제작사 기준 (체크한 제작사가 2개 이상 · 오른쪽 클릭한 것이 제작사일 때만, 레이블은 빼고 셈)
		int studios = 0;
		for (const CatRow& r : checked)
			if (r.kind == CAT_VALUE)
				++studios;
		CString merge;
		merge.Format(L"제작사 병합(%d) - '%s' 기준", studios, static_cast<LPCWSTR>(m_catRows[row].value));
		menu.AppendMenu(MF_STRING | (studios >= 2 && m_catRows[row].kind == CAT_VALUE ? 0 : MF_GRAYED), ID_STUDIO_MERGECHECKED, merge);
	}
	CString del;
	del.Format(L"%s 삭제(%d)\tDel", m_mode == MODE_TAG ? L"태그" : (m_mode == MODE_COLLECTION ? L"컬렉션" : L"제작사"),
		static_cast<int>(checked.size()));
	menu.AppendMenu(MF_STRING, ID_CAT_DELETECHECKED, del);
	menu.AppendMenu(MF_SEPARATOR);
	menu.AppendMenu(MF_STRING, ID_CAT_UNCHECKALL, L"체크 모두 해제");
	DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, this);
	return true;
}

bool CRuliTissueDlg::MergeStudioInto(const CString& src, const CString& dst)
{
	// 제작사 src 를 dst 로 합침 - 영상의 제작사 · 하위 제작사 · 레이블의 상위 제작사를 dst 로, 품번 DB 항목을 dst 로 옮김,
	//  src 이름 · 서브이름은 dst 의 서브이름에 추가 (붙여넣기 · txt 에서 그 이름으로 적혀도 dst), 링크는 합치고, 이미지 · 메모는 dst 가 비어 있으면 가져옴
	const int si0 = m_lib.FindNamed(LIST_STUDIO, src);
	const int di0 = m_lib.FindNamed(LIST_STUDIO, dst);
	if (si0 < 0 || di0 < 0 || si0 == di0)
		return false;
	const NamedInfo from = m_lib.studios[si0];
	const CString srcName = from.name, dstName = m_lib.studios[di0].name;
	m_lib.RenameNamedInVideos(LIST_STUDIO, srcName, dstName);   // 영상 · 하위 제작사 · 레이블의 상위 제작사
	NamedInfo& to = m_lib.studios[m_lib.FindNamed(LIST_STUDIO, dstName)];
	// 서브이름: dst 서브이름 + src 이름 + src 서브이름 (중복 · dst 이름과 같은 것 제외)
	{
		std::vector<CString> names = CVideoLibrary::SplitLines(to.subName);
		std::vector<CString> add = CVideoLibrary::SplitLines(from.subName);
		add.insert(add.begin(), srcName);
		for (CString a : add)
		{
			a.Trim();
			if (a.IsEmpty() || a.CompareNoCase(dstName) == 0)
				continue;
			bool dup = false;
			for (const CString& n : names)
				if (n.CompareNoCase(a) == 0) { dup = true; break; }
			if (!dup)
				names.push_back(a);
		}
		CString joined;
		for (const CString& n : names)
			joined += (joined.IsEmpty() ? CString() : CString(L"\n")) + n;
		to.subName = joined;
	}
	// 링크: 합침 (중복 제외)
	{
		std::vector<CString> urls = CVideoLibrary::SplitLines(to.urls);
		for (CString u : CVideoLibrary::SplitLines(from.urls))
		{
			u.Trim();
			if (u.IsEmpty())
				continue;
			bool dup = false;
			for (const CString& x : urls)
				if (x.CompareNoCase(u) == 0) { dup = true; break; }
			if (!dup)
				urls.push_back(u);
		}
		CString joined;
		for (const CString& u : urls)
			joined += (joined.IsEmpty() ? CString() : CString(L"\n")) + u;
		to.urls = joined;
	}
	// 품번 DB 항목 (시리즈): src 의 항목을 dst 뒤에 붙임
	if (!from.series.IsEmpty())
	{
		std::vector<SeriesInfo> list = CVideoLibrary::ParseSeries(to.series);
		for (const SeriesInfo& x : CVideoLibrary::ParseSeries(from.series))
			list.push_back(x);
		to.series = CVideoLibrary::JoinSeries(list);
	}
	if (to.image.IsEmpty() || !::PathFileExistsW(to.image))
		to.image = from.image;
	{
		CString m1 = to.memo, m2 = from.memo;
		m1.Trim();
		m2.Trim();
		if (m1.IsEmpty())
			to.memo = from.memo;
		else if (!m2.IsEmpty() && m1.Find(m2) < 0)
			to.memo += L"\n" + from.memo;   // 둘 다 있으면 이어 붙임
	}
	if (from.favorite)
		to.favorite = true;
	// 상위 제작사: dst 의 상위가 src 였으면(RenameNamedInVideos 로 자기 자신이 됨) src 의 상위로
	if (to.parent.CompareNoCase(dstName) == 0)
		to.parent = (from.parent.CompareNoCase(dstName) == 0) ? CString() : from.parent;
	// src 항목 삭제
	m_lib.studios.erase(m_lib.studios.begin() + m_lib.FindNamed(LIST_STUDIO, srcName));
	// 순환 정리: 상위를 따라 올라가다 자기 자신으로 돌아오면 그 제작사의 상위를 비움 (dst 부터)
	auto breakCycle = [this](int start)
	{
		std::set<int> seen;
		int cur = start;
		for (int guard = 0; guard < 64 && cur >= 0; ++guard)
		{
			if (!seen.insert(cur).second)
				break;
			CString p = m_lib.studios[cur].parent;
			p.Trim();
			if (p.IsEmpty())
				return;
			const int pi = m_lib.FindNamed(LIST_STUDIO, p);
			if (pi == start)
			{
				m_lib.studios[start].parent.Empty();
				return;
			}
			cur = pi;
		}
	};
	const int dIdx = m_lib.FindNamed(LIST_STUDIO, dstName);
	if (dIdx >= 0)
		breakCycle(dIdx);
	for (size_t k = 0; k < m_lib.studios.size(); ++k)
		breakCycle(static_cast<int>(k));
	return true;
}

void CRuliTissueDlg::OnStudioMerge()
{
	// 제작사 탭: 선택한 제작사(원래)를 고른 제작사(대상)에 병합
	if (m_mode != MODE_STUDIO || m_catSelKind != CAT_VALUE || m_catSelValue.IsEmpty())
		return;
	const CString src = m_catSelValue;
	if (m_lib.FindNamed(LIST_STUDIO, src) < 0)
		return;
	CNamePickDlg dlg(m_lib, LIST_STUDIO, CString(), this);
	dlg.m_single = true;
	dlg.m_exclude = src;
	dlg.m_caption = L"'" + src + L"' 제작사를 병합할 제작사 선택";
	if (dlg.DoModal() != IDOK)
		return;
	CString dst = dlg.m_result;
	dst.Trim();
	const int d = m_lib.FindNamed(LIST_STUDIO, dst);   // 서브이름으로 골라도 제작사 이름으로
	if (d < 0)
	{
		AfxMessageBox(dst.IsEmpty() ? CString(L"병합할 제작사를 고르세요. (레이블은 고를 수 없습니다)")
			: L"목록에 있는 제작사를 고르세요. ('" + dst + L"' 은(는) 등록된 제작사가 아닙니다)", MB_ICONINFORMATION);
		return;
	}
	dst = m_lib.studios[d].name;
	if (dst.CompareNoCase(src) == 0)
		return;
	int videos = 0;
	for (const VideoItem& v : m_lib.items)
	{
		CString s = v.studio;
		if (s.Trim().CompareNoCase(src) == 0)
			++videos;
	}
	CString msg;
	msg.Format(L"제작사 '%s'을(를) '%s'(으)로 병합할까요?\n\n"
		L"영상 %d개의 제작사가 '%s'(으)로 바뀌고, 하위 제작사 · 품번 DB 항목(레이블 포함)도 '%s' 쪽으로 옮겨집니다.\n"
		L"'%s' 의 이름 · 서브이름은 '%s' 의 서브이름에 추가되고(붙여넣기 · txt 에서 그 이름으로 적혀도 '%s'), 링크는 합쳐지며, 이미지 · 메모는 비어 있을 때만 가져옵니다.\n"
		L"'%s' 항목은 삭제됩니다.",
		static_cast<LPCWSTR>(src), static_cast<LPCWSTR>(dst), videos, static_cast<LPCWSTR>(dst), static_cast<LPCWSTR>(dst),
		static_cast<LPCWSTR>(src), static_cast<LPCWSTR>(dst), static_cast<LPCWSTR>(dst), static_cast<LPCWSTR>(src));
	if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
		return;
	CommitDetails();
	if (!MergeStudioInto(src, dst))
		return;
	m_lib.RefreshDerivedLabels();
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
	m_catChecked[MODE_STUDIO].clear();
	m_catSelKind = CAT_VALUE;
	m_catSelValue = dst;   // 남은 제작사 선택
	RebuildCategories();
	if (m_curItem >= 0)
		ShowDetails(m_curItem);
	UpdateStatus();
}

void CRuliTissueDlg::OnStudioMergeChecked()
{
	// 체크한 제작사 병합: 오른쪽 클릭한(선택한) 제작사 기준 - 나머지 체크한 제작사는 그 제작사로 합쳐지고 항목은 삭제 (체크한 레이블은 건드리지 않음)
	if (m_mode != MODE_STUDIO || m_catSelKind != CAT_VALUE || m_catSelValue.IsEmpty() || !IsCatChecked(CAT_VALUE, m_catSelValue))
		return;
	const int t = m_lib.FindNamed(LIST_STUDIO, m_catSelValue);
	if (t < 0)
		return;
	const CString keep = m_lib.studios[t].name;
	std::vector<CString> others;
	for (const CatRow& r : CheckedCatRows())
		if (r.kind == CAT_VALUE && r.value.CompareNoCase(keep) != 0 && m_lib.FindNamed(LIST_STUDIO, r.value) >= 0)
			others.push_back(r.value);
	if (others.empty())
		return;
	CString msg;
	msg.Format(L"체크한 제작사 %d개를 '%s'(으)로 병합할까요?\n\n", static_cast<int>(others.size()), static_cast<LPCWSTR>(keep));
	for (size_t k = 0; k < others.size() && k < 15; ++k)
	{
		int videos = 0;
		for (const VideoItem& v : m_lib.items)
		{
			CString s = v.studio;
			if (s.Trim().CompareNoCase(others[k]) == 0)
				++videos;
		}
		CString line;
		line.Format(L"  %s  (영상 %d개)\n", static_cast<LPCWSTR>(others[k]), videos);
		msg += line;
	}
	if (others.size() > 15)
	{
		CString more;
		more.Format(L"  … 외 %d개\n", static_cast<int>(others.size() - 15));
		msg += more;
	}
	msg += L"\n영상의 제작사 · 하위 제작사 · 품번 DB 항목(레이블 포함)은 '" + keep + L"' 쪽으로 옮겨지고, 병합되는 제작사의 이름 · 서브이름은 '" + keep +
		L"' 의 서브이름에 추가됩니다. 링크는 합쳐지고 이미지 · 메모는 비어 있을 때만 가져온 뒤 그 제작사 항목은 삭제됩니다.";
	if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
		return;
	CommitDetails();
	for (const CString& n : others)
		MergeStudioInto(n, keep);
	m_lib.RefreshDerivedLabels();
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
	m_catChecked[MODE_STUDIO].clear();
	m_catSelKind = CAT_VALUE;
	m_catSelValue = keep;
	RebuildCategories();
	if (m_curItem >= 0)
		ShowDetails(m_curItem);
	UpdateStatus();
}

void CRuliTissueDlg::OnCatMerge()
{
	// 태그 탭: 선택한 태그(원래)를 고른 태그(대상)에 병합 - 영상의 원래 태그는 대상 태그로 바뀌고, 원래 태그는 목록에서 삭제
	if (m_mode != MODE_TAG || m_catSelKind != CAT_VALUE || m_catSelValue.IsEmpty())
		return;
	const CString src = m_catSelValue;
	CNamePickDlg dlg(m_lib, LIST_TAG, CString(), this);
	dlg.m_single = true;
	dlg.m_exclude = src;
	dlg.m_caption = L"'" + src + L"' 태그를 병합할 태그 선택";
	if (dlg.DoModal() != IDOK)
		return;
	CString dst = dlg.m_result;
	dst.Trim();
	{
		const int d = m_lib.FindNamed(LIST_TAG, dst);   // 다른 이름으로 골라도 태그 이름으로
		if (d >= 0)
			dst = m_lib.tagInfos[d].name;
	}
	if (dst.IsEmpty() || dst.CompareNoCase(src) == 0)
		return;

	const std::map<CString, int> counts = m_lib.CountNamed(LIST_TAG);
	CString key = src;
	key.MakeLower();
	auto it = counts.find(key);
	const int count = (it != counts.end()) ? it->second : 0;
	CString msg;
	msg.Format(L"태그 '%s'을(를) '%s'에 병합할까요?\n\n동영상 %d개의 '%s' 태그가 '%s'(으)로 바뀌고, '%s'은(는) 태그 목록에서 삭제됩니다.",
		static_cast<LPCWSTR>(src), static_cast<LPCWSTR>(dst), count, static_cast<LPCWSTR>(src), static_cast<LPCWSTR>(dst), static_cast<LPCWSTR>(src));
	if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
		return;

	CommitDetails();
	m_lib.RenameNamedInVideos(LIST_TAG, src, dst);   // 영상의 태그 바꿈 (이미 대상 태그가 있으면 하나로)
	const int si = m_lib.FindNamed(LIST_TAG, src);
	const int di = m_lib.FindNamed(LIST_TAG, dst);
	if (si >= 0 && di < 0)
		m_lib.tagInfos[si].name = dst;   // 대상이 목록에 없으면 원래 항목 이름만 바꿈 (즐겨찾기 유지)
	else if (si >= 0)
	{
		if (m_lib.tagInfos[si].favorite)
			m_lib.tagInfos[di].favorite = true;   // 원래 태그가 즐겨찾기면 대상도
		m_lib.tagInfos.erase(m_lib.tagInfos.begin() + si);
	}
	else if (di < 0)
	{
		NamedInfo info;
		info.name = dst;
		m_lib.tagInfos.push_back(info);
	}
	m_lib.Save();

	m_catSelKind = CAT_VALUE;
	m_catSelValue = dst;   // 병합한 태그 선택
	RebuildCategories();
	if (m_curItem >= 0)
		ShowDetails(m_curItem);
	UpdateStatus();
}

void CRuliTissueDlg::ToggleTagFavorite(const CString& tag)
{
	if (tag.IsEmpty())
		return;
	int n = m_lib.FindNamed(LIST_TAG, tag);
	if (n < 0)
	{
		// 영상에만 쓰이고 태그 목록에 없던 태그 → 목록에 추가해서 즐겨찾기 저장
		NamedInfo info;
		info.name = tag;
		m_lib.tagInfos.push_back(info);
		n = static_cast<int>(m_lib.tagInfos.size()) - 1;
	}
	m_lib.tagInfos[n].favorite = !m_lib.tagInfos[n].favorite;
	m_lib.Save();
	m_catSelKind = CAT_VALUE;
	m_catSelValue = tag;
	RebuildCategories();   // 즐겨찾기가 앞으로 오도록 다시 정렬 (선택은 이름으로 유지)
}

// 제작사 레벨: 하위 제작사가 없는 제작사 = 0, 상위 제작사 = 1 + 하위 제작사 중 가장 큰 레벨
//  → 맨 아래 제작사는 늘 기본색, 하위 아래에 하위가 생기면 위쪽 레벨이 모두 다시 계산됨
void CRuliTissueDlg::ComputeStudioLevels()
{
	m_studioLevel.clear();
	std::map<CString, std::vector<CString>> kids;   // 상위(소문자) → 하위(소문자)
	for (const NamedInfo& s : m_lib.studios)
	{
		CString p = s.parent;
		p.Trim();
		if (p.IsEmpty() || m_lib.FindNamed(LIST_STUDIO, p) < 0)
			continue;
		CString pk = m_lib.studios[m_lib.FindNamed(LIST_STUDIO, p)].name, k = s.name;
		pk.MakeLower();
		k.MakeLower();
		if (pk != k)
			kids[pk].push_back(k);
	}
	std::set<CString> busy;   // 순환 연결 방지
	std::function<int(const CString&)> level = [&](const CString& k) -> int
	{
		auto it = m_studioLevel.find(k);
		if (it != m_studioLevel.end())
			return it->second;
		if (!busy.insert(k).second)
			return 0;
		int lv = 0;
		auto kit = kids.find(k);
		if (kit != kids.end())
			for (const CString& c : kit->second)
				lv = (std::max)(lv, level(c) + 1);
		busy.erase(k);
		m_studioLevel[k] = lv;
		return lv;
	};
	for (const NamedInfo& s : m_lib.studios)
	{
		CString k = s.name;
		k.MakeLower();
		level(k);
	}
}

COLORREF CRuliTissueDlg::StudioLevelBack(const CString& studioName) const
{
	const COLORREF base = TCOL(TC_CARD);
	CString k = studioName;
	k.MakeLower();
	auto it = m_studioLevel.find(k);
	const int lv = (it == m_studioLevel.end()) ? 0 : it->second;
	if (lv <= 0)
		return base;
	// 레벨 1 파랑 · 2 초록 · 3 주황 · 4 분홍 (레이블 보라와 겹치지 않게), 5 부터 다시 - 기본 카드색에 섞어서 테마와 어울리게
	static const COLORREF hues[] = { RGB(0x4A, 0x8F, 0xD9), RGB(0x3F, 0xB5, 0x8A), RGB(0xD9, 0x9A, 0x3A), RGB(0xD9, 0x5A, 0x7A) };
	const COLORREF h = hues[(lv - 1) % 4];
	const int t = 30;   // 섞는 비율 (%)
	return RGB((GetRValue(base) * (100 - t) + GetRValue(h) * t) / 100,
		(GetGValue(base) * (100 - t) + GetGValue(h) * t) / 100,
		(GetBValue(base) * (100 - t) + GetBValue(h) * t) / 100);
}

void CRuliTissueDlg::SetNamedMemoTarget(int kind, const CString& name)
{
	if (!m_editNamedMemo.GetSafeHwnd())
		return;
	CommitNamedMemo();
	const bool relayout = ((m_memoKind != 0) != (kind != 0));
	m_memoKind = kind;
	m_memoName = name;
	CString memo;
	if (kind == 1)
	{
		const int n = m_lib.FindNamed(LIST_STUDIO, name);
		if (n >= 0) memo = m_lib.studios[n].memo;
	}
	else if (kind == 2)
	{
		const int n = m_lib.FindLabel(name);
		if (n >= 0) memo = m_lib.labelInfos[n].memo;
	}
	memo.Replace(L"\r\n", L"\n");
	memo.Replace(L"\n", L"\r\n");
	m_memoLoading = true;
	m_editNamedMemo.SetWindowText(memo);
	m_memoLoading = false;
	m_memoDirty = false;
	if (relayout && m_layoutReady)
	{
		CRect client;
		GetClientRect(&client);
		LayoutControls(client.Width(), client.Height());
	}
}

void CRuliTissueDlg::CommitNamedMemo()
{
	if (!m_memoDirty || m_memoKind == 0 || !m_editNamedMemo.GetSafeHwnd())
		return;
	m_memoDirty = false;
	CString memo;
	m_editNamedMemo.GetWindowText(memo);
	memo.Replace(L"\r\n", L"\n");
	memo.TrimRight();
	NamedInfo* target = nullptr;
	if (m_memoKind == 1)
	{
		const int n = m_lib.FindNamed(LIST_STUDIO, m_memoName);
		if (n >= 0) target = &m_lib.studios[n];
	}
	else
	{
		const int n = m_lib.FindLabel(m_memoName);
		if (n >= 0) target = &m_lib.labelInfos[n];
	}
	if (!target || target->memo == memo)
		return;
	target->memo = memo;
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
	// 목록의 메모 열(카드 셋째 줄)도 갱신
	CString oneLine = memo;
	oneLine.Replace(L'\n', L' ');
	for (size_t r = 0; r < m_catRows.size(); ++r)
	{
		const bool same = (m_memoKind == 1 ? m_catRows[r].kind == CAT_VALUE : m_catRows[r].kind == CAT_LABEL)
			&& m_catRows[r].value.CompareNoCase(m_memoName) == 0;
		if (same)
			m_listCat.SetItemText(static_cast<int>(r), 2, oneLine);
	}
}

void CRuliTissueDlg::OnNamedMemoChanged()
{
	if (!m_memoLoading)
		m_memoDirty = true;
}

void CRuliTissueDlg::OnNamedMemoKillFocus()
{
	CommitNamedMemo();
}

void CRuliTissueDlg::UpdateLabelStrip(const CString& studioName, const CString& labelName)
{
	if (!m_labelStrip.GetSafeHwnd())
		return;
	std::vector<int> labels;
	m_stripOwner = studioName;
	if (!studioName.IsEmpty())
	{
		// 제작사: [상위 제작사] + [하위 제작사들] + [하위 레이블들] (제작사 카드 = 음수 코드)
		const int self = m_lib.FindNamed(LIST_STUDIO, studioName);
		if (self >= 0 && !m_lib.studios[self].parent.IsEmpty())
		{
			const int pn = m_lib.FindNamed(LIST_STUDIO, m_lib.studios[self].parent);
			if (pn >= 0 && pn != self)
				labels.push_back(-(pn + 1));
		}
		for (int ci : m_lib.ChildStudiosOf(studioName))
			labels.push_back(-(ci + 1));
		for (int li : m_lib.LabelsOf(studioName))
			labels.push_back(li);
	}
	if (!labelName.IsEmpty())
	{
		// 레이블: 상위 제작사 카드 하나 (상위가 없으면 카드 없음)
		const int li = m_lib.FindLabel(labelName);
		const int sn = (li >= 0) ? m_lib.FindNamed(LIST_STUDIO, m_lib.labelInfos[li].parent) : -1;
		if (sn >= 0)
			labels.push_back(-(sn + 1));
	}
	const bool relayout = (labels.size() != m_stripLabels.size()) || m_stripForActor;
	m_stripForActor = false;
	m_stripCounts.clear();
	m_stripLabels = labels;
	m_labelStrip.SetCount(static_cast<int>(m_stripLabels.size()));
	if (relayout && m_layoutReady)
	{
		CRect client;
		GetClientRect(&client);
		LayoutControls(client.Width(), client.Height());   // 카드 줄 수만큼 미리보기 높이 조정
	}
	m_labelStrip.Invalidate(FALSE);
}

CRect CRuliTissueDlg::StudioCardXRect(const CRect& card)
{
	// 한 줄 카드 오른쪽 끝, 세로 가운데
	const int size = (std::max)(10, (std::min)(DY(12), card.Height() * 60 / 100));   // 카드가 커져도 × 크기는 그대로
	const int pad = (std::max)(3, DX(3));
	const int top = card.top + (card.Height() - size) / 2;
	return CRect(card.right - pad - size, top, card.right - pad, top + size);
}

void CRuliTissueDlg::ClearStudioCard(bool labelCard)
{
	if (m_curItem < 0 || IsItemOffline(m_curItem) || !m_studioChips.GetSafeHwnd())
		return;
	if (labelCard)
	{
		// 레이블만 비움 (제작사는 그대로)
		if (m_labelChips.GetSafeHwnd())
		{
			m_labelChips.SetTags({});
			if (m_labelChips.m_onChanged)
				m_labelChips.m_onChanged();
		}
	}
	else
	{
		// 제작사 비움 + 그 제작사의 레이블도 (상위 제작사가 없는 공용 레이블은 그대로)
		CString studio;
		m_editStudio.GetWindowText(studio);
		studio.Trim();
		bool clearLabel = false;
		if (LabelRowShown())
		{
			const int li = m_lib.FindLabel(m_labelChips.Tags()[0]);
			clearLabel = (li >= 0 && !studio.IsEmpty() && m_lib.labelInfos[li].parent.CompareNoCase(studio) == 0);
		}
		if (clearLabel && m_labelChips.GetSafeHwnd())
			m_labelChips.SetTags({});
		m_studioChips.SetTags({});
		if (m_studioChips.m_onChanged)
			m_studioChips.m_onChanged();
	}
	OnDetailsChanged();
	RelayoutIfLabelRowChanged();
	{ m_studioCard.Invalidate(FALSE); if (m_labelCard.GetSafeHwnd()) m_labelCard.Invalidate(FALSE); }
	if (m_labelCard.GetSafeHwnd())
		m_labelCard.Invalidate(FALSE);
}

void CRuliTissueDlg::OpenStudioCardTarget(int which)
{
	if (m_curItem < 0)
		return;
	CString studio;
	m_editStudio.GetWindowText(studio);
	studio.Trim();
	const bool label = (which == 1) ? false : LabelRowShown();
	const CString name = label ? m_labelChips.Tags()[0] : studio;
	if (name.IsEmpty())
	{
		OnBnClickedPickStudio();   // 비어 있으면 선택 창
		return;
	}
	OpenNamedTarget(name, label);
}

void CRuliTissueDlg::OpenNamedTarget(const CString& name, bool label)
{
	if (name.IsEmpty())
		return;
	CommitDetails();
	if (m_mode != MODE_STUDIO)
		OnModeChanged(IDC_RADIO_STUDIO);
	else if (!m_drill.IsEmpty())
		BackToList();
	for (int pass = 0; pass < 2; ++pass)
	{
		for (size_t r = 0; r < m_catRows.size(); ++r)
		{
			if (m_catRows[r].kind == (label ? CAT_LABEL : CAT_VALUE) && m_catRows[r].value.CompareNoCase(name) == 0)
			{
				DrillIntoCategory(static_cast<int>(r));   // 그 제작사 / 레이블의 영상
				return;
			}
		}
		// 검색어 때문에 목록에 없으면 검색을 지우고 다시
		m_editSearch.SetWindowText(L"");
		RebuildCategories();
	}
}

Gdiplus::Bitmap* CRuliTissueDlg::GetStudioLogo(const CString& path)
{
	if (path.IsEmpty())
		return nullptr;
	CString key = path;
	key.MakeLower();
	auto it = m_studioLogos.find(key);
	if (it != m_studioLogos.end())
		return it->second.get();

	EnsureGdiPlus();
	std::unique_ptr<Gdiplus::Bitmap> bmp;
	if (::PathFileExistsW(path))
	{
		// PNG 등은 투명도까지 그대로 읽음 (암호화된 이미지는 메모리에서 복호화한 스트림으로)
		if (IStream* s = OpenImageFileStream(path))
		{
			std::unique_ptr<Gdiplus::Bitmap> tmp(Gdiplus::Bitmap::FromStream(s));
			if (tmp && tmp->GetLastStatus() == Gdiplus::Ok && tmp->GetWidth() > 0 && tmp->GetHeight() > 0)
			{
				// 스트림과 분리된 복사본 (스트림을 바로 놓아도 되게)
				bmp = std::make_unique<Gdiplus::Bitmap>(static_cast<INT>(tmp->GetWidth()), static_cast<INT>(tmp->GetHeight()), PixelFormat32bppPARGB);
				Gdiplus::Graphics g(bmp.get());
				g.DrawImage(tmp.get(), 0, 0, static_cast<INT>(tmp->GetWidth()), static_cast<INT>(tmp->GetHeight()));
			}
			tmp.reset();
			s->Release();
		}
		if (bmp && bmp->GetLastStatus() != Gdiplus::Ok)
			bmp.reset();
		if (!bmp)
		{
			// GDI+ 로 못 읽는 형식(WebP · SVG 등)은 WIC / Direct2D 로 읽어서 변환 - 32비트면 투명도 그대로 (알파 미리 곱한 BGRA)
			CImage img;
			if (LoadImageFile(img, path) && !img.IsNull())
			{
				const int w = img.GetWidth(), h = img.GetHeight();
				if (img.GetBPP() == 32 && img.GetPitch() > 0)
				{
					Gdiplus::Bitmap wrap(w, h, img.GetPitch(), PixelFormat32bppPARGB, static_cast<BYTE*>(img.GetBits()));   // CImage 메모리를 그대로 (위→아래)
					bmp = std::make_unique<Gdiplus::Bitmap>(w, h, PixelFormat32bppPARGB);
					Gdiplus::Graphics g(bmp.get());
					g.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
					g.DrawImage(&wrap, 0, 0, w, h);
				}
				else
					bmp.reset(Gdiplus::Bitmap::FromHBITMAP(static_cast<HBITMAP>(img), nullptr));
				if (bmp && bmp->GetLastStatus() != Gdiplus::Ok)
					bmp.reset();
			}
		}
	}
	Gdiplus::Bitmap* result = bmp.get();
	m_studioLogos[key] = std::move(bmp);
	return result;
}

void CRuliTissueDlg::OnNewStudio()
{
	CommitDetails();
	CString name;
	if (!AskNewName(L"새 제작사", L"제작사 이름", name))
		return;
	if (m_lib.FindNamed(LIST_STUDIO, name) >= 0 || m_lib.FindLabel(name) >= 0)
	{
		AfxMessageBox(L"같은 이름의 제작사 또는 레이블이 이미 있습니다.", MB_ICONINFORMATION);
		return;
	}
	NamedInfo n;
	n.name = name;
	m_lib.studios.push_back(n);
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
	m_catSelKind = CAT_VALUE;
	m_catSelValue = name;
	RebuildCategories();
	OpenListManager(LIST_STUDIO, name);   // 이미지 · 레이블 · 시리즈 입력
}

void CRuliTissueDlg::OnNewLabel()
{
	CommitDetails();
	CString name;
	if (!AskNewName(L"새 레이블", L"레이블 이름 (상위 제작사는 다음 창에서 지정)", name))
		return;
	if (m_lib.FindNamed(LIST_STUDIO, name) >= 0 || m_lib.FindLabel(name) >= 0)
	{
		AfxMessageBox(L"같은 이름의 제작사 또는 레이블이 이미 있습니다.", MB_ICONINFORMATION);
		return;
	}
	NamedInfo n;
	n.name = name;   // 상위 제작사 없음 (관리 창에서 지정)
	m_lib.labelInfos.push_back(n);
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
	m_catSelKind = CAT_LABEL;
	m_catSelValue = name;
	RebuildCategories();
	OpenListManager(LIST_STUDIO, name);   // 관리 창에서 그 레이블 선택 → 상위 · 시리즈 입력
}

void CRuliTissueDlg::OnNewTag()
{
	CommitDetails();
	CString name;
	if (!AskNewName(L"새 태그", L"태그 이름", name))
		return;
	if (m_lib.FindNamed(LIST_TAG, name) >= 0)
	{
		AfxMessageBox(L"같은 이름의 태그가 이미 있습니다.", MB_ICONINFORMATION);
		return;
	}
	NamedInfo n;
	n.name = name;
	m_lib.tagInfos.push_back(n);
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
	m_catSelKind = CAT_VALUE;
	m_catSelValue = name;
	RebuildCategories();
}

void CRuliTissueDlg::OnNamedHeaderEdit()
{
	if (CollectionHeaderShown())
	{
		RenameSelectedCollection();   // 컬렉션 편집 (제목 · 커버 · 메모)
		return;
	}
	if (m_mode == MODE_STUDIO && !m_drill.IsEmpty() && !m_catValue.IsEmpty())
	{
		OpenListManager(LIST_STUDIO, m_catValue);   // 제작사 / 레이블 관리 창 (그 항목 선택)
		if (NamedHeaderShown())
		{
			UpdateCollectionHeader();
			CRect client;
			GetClientRect(&client);
			LayoutControls(client.Width(), client.Height());
		}
	}
}

void CRuliTissueDlg::UpdateCollectionHeader()
{
	if (!NamedHeaderShown() || !m_colInfo.GetSafeHwnd())
		return;
	m_headerLabels.clear();
	m_headerSubIsStudio = false;
	if (m_mode == MODE_STUDIO)
	{
		// 제작사 / 레이블 영상 화면: 로고 + 이름(서브이름) · 메모, 제작사는 하위 레이블 이미지 칸
		const bool isLabel = (m_catKind == CAT_LABEL);
		const CString name = m_catValue;
		const int idx = isLabel ? m_lib.FindLabel(name) : m_lib.FindNamed(LIST_STUDIO, name);
		const NamedInfo* info = (idx >= 0) ? (isLabel ? &m_lib.labelInfos[idx] : &m_lib.studios[idx]) : nullptr;
		CString subLine = isLabel ? L"레이블" : L"제작사";
		if (info)
		{
			CString subs;
			for (const CString& s : CVideoLibrary::SplitLines(info->subName))
				subs += (subs.IsEmpty() ? CString() : CString(L" / ")) + s;
			if (!subs.IsEmpty())
				subLine += L" (" + subs + L")";
			if (!info->parent.IsEmpty())
				subLine += L" · 상위 제작사: " + info->parent;
		}
		if (!m_drillCount.IsEmpty())
			subLine += L" · 영상 " + m_drillCount + L"편";
		m_colInfo.SetInfo(info ? info->name : name, subLine, info ? info->memo : CString(), info && info->favorite);
		std::vector<CCollectionInfoPanel::SubItem> subs;
		CString caption = L"레이블 (더블클릭: 그 레이블의 영상)";
		COLORREF tileBack = TCOL(TC_LABELCARD);
		if (!isLabel && idx >= 0)
		{
			// 제작사 영상 화면: 직속 상위 제작사(▲) + 하위 제작사(└) 작은 칸 - 더블클릭하면 그 제작사 영상 화면으로
			const NamedInfo& self = m_lib.studios[idx];
			CString parent = self.parent;
			parent.Trim();
			const int pn = parent.IsEmpty() ? -1 : m_lib.FindNamed(LIST_STUDIO, parent);
			if (pn >= 0 && pn != idx)
			{
				CCollectionInfoPanel::SubItem it;
				it.name = L"\x25B2 " + m_lib.studios[pn].name;   // ▲ 상위
				it.img = GetStudioLogo(m_lib.studios[pn].image);
				it.back = StudioLevelBack(m_lib.studios[pn].name);   // 제작사 카드처럼 레벨 색
				subs.push_back(it);
				m_headerLabels.push_back(m_lib.studios[pn].name);
			}
			// 하위: 영상 수가 많은 순 (같으면 이름 순) - 1순위는 상위 → 하위 순서
			std::vector<int> kids;
			for (int ci : m_lib.ChildStudiosOf(self.name))
				if (ci != idx && ci != pn)
					kids.push_back(ci);
			std::map<int, int> videoCount;
			if (!kids.empty())
			{
				std::map<CString, int> studioOf;   // 영상 제작사 글자(소문자) → studios 인덱스 (같은 이름은 한 번만 찾음)
				std::set<CString> seenWork;   // 분할 영상 합쳐 보기: 묶음 = 1편
				for (const VideoItem& v : m_lib.items)
				{
					if (v.studio.IsEmpty())
						continue;
					CString key = v.studio;
					key.MakeLower();
					auto f = studioOf.find(key);
					if (f == studioOf.end())
						f = studioOf.emplace(key, m_lib.FindStudioLoose(v.studio)).first;
					if (f->second >= 0 && CountOnce(seenWork, static_cast<int>(&v - m_lib.items.data()), key))
						++videoCount[f->second];
				}
			}
			std::stable_sort(kids.begin(), kids.end(), [&](int a, int b)
			{
				const int ca = videoCount[a], cb = videoCount[b];
				if (ca != cb)
					return ca > cb;
				return ::StrCmpLogicalW(m_lib.studios[a].name, m_lib.studios[b].name) < 0;
			});
			for (int ci : kids)
			{
				CCollectionInfoPanel::SubItem it;
				it.name = L"\x2514 " + m_lib.studios[ci].name;   // └ 하위
				it.img = GetStudioLogo(m_lib.studios[ci].image);
				it.back = StudioLevelBack(m_lib.studios[ci].name);
				subs.push_back(it);
				m_headerLabels.push_back(m_lib.studios[ci].name);
			}
			if (!subs.empty())
			{
				m_headerSubIsStudio = true;
				caption = L"상위 \x00B7 하위 제작사 (더블클릭: 그 제작사의 영상)";
				tileBack = kCardBack;   // 제작사 카드 색
			}
		}
		if (isLabel && info)
		{
			// 레이블 영상 화면: 상위 제작사 칸 (더블클릭하면 제작사 영상 화면으로 올라감)
			const int sn = m_lib.FindNamed(LIST_STUDIO, info->parent);
			if (sn >= 0)
			{
				CCollectionInfoPanel::SubItem it;
				it.name = m_lib.studios[sn].name;
				it.img = GetStudioLogo(m_lib.studios[sn].image);
				it.back = StudioLevelBack(it.name);   // 제작사 카드처럼 레벨 색
				subs.push_back(it);
				m_headerLabels.push_back(it.name);
				m_headerSubIsStudio = true;
				caption = L"상위 제작사 (더블클릭: 제작사 영상으로)";
				tileBack = kCardBack;   // 제작사 카드 색
			}
		}
		m_colInfo.SetSubItems(caption, subs, tileBack);
		// 로고: 등록 이미지 → 없으면 카메라 아이콘
		bool shown = false;
		if (info && !info->image.IsEmpty() && ::PathFileExistsW(info->image))
			shown = m_colCover.SetImageFile(info->image);
		if (!shown)
		{
			const COLORREF back = isLabel ? TCOL(TC_LABELCARD) : kCardBack;
			m_colCover.SetDefaultImage([back](CDC* dc, const CRect& rc)
			{
				dc->FillSolidRect(rc, back);
				VectorIcon::Camera(dc, rc, RGB(255, 255, 255), 0.5);
			});
		}
		return;
	}
	m_colInfo.SetSubItems(CString(), {}, TCOL(TC_LABELCARD));
	const CString name = m_catValue;
	const int ci = m_lib.FindCollection(name);
	int count = 0, first = -1;
	std::set<CString> seenWork;   // 분할 영상 합쳐 보기: 묶음 = 1편
	for (size_t i = 0; i < m_lib.items.size(); ++i)
		if (m_lib.InCollection(m_lib.items[i], name))
		{
			if (first < 0) first = static_cast<int>(i);
			if (CountOnce(seenWork, static_cast<int>(i)))
				++count;
		}
	CString subLine;
	subLine.Format(L"컬렉션 · 영상 %d편", count);
	m_colInfo.SetInfo(ci >= 0 ? m_lib.collectionInfos[ci].name : name, subLine,
		ci >= 0 ? m_lib.collectionInfos[ci].memo : CString(), ci >= 0 && m_lib.collectionInfos[ci].favorite);
	// 커버: 고유 커버 → 대표 영상(처음 들어 있는 영상)의 이미지 → 컬렉션 아이콘
	bool shown = false;
	if (ci >= 0 && !m_lib.collectionInfos[ci].image.IsEmpty() && ::PathFileExistsW(m_lib.collectionInfos[ci].image))
		shown = m_colCover.SetImageFile(m_lib.collectionInfos[ci].image);
	if (!shown && first >= 0)
	{
		const CString img = FindImageFor(m_lib.items[first].path);
		if (!img.IsEmpty())
			shown = m_colCover.SetImageFile(img, true);   // 영상 이미지: SFW 옵션이면 모자이크
	}
	if (!shown)
	{
		const COLORREF back = kCardBack;
		m_colCover.SetDefaultImage([back](CDC* dc, const CRect& rc)
		{
			dc->FillSolidRect(rc, back);
			VectorIcon::Collection(dc, rc, RGB(255, 255, 255), 0.5);
		});
	}
}

void CRuliTissueDlg::OnNewCollection()
{
	CommitDetails();
	CCollectionEditDlg dlg(this, L"새 컬렉션");
	dlg.m_titleTaken = [this](const CString& t) { return m_lib.FindCollection(t) >= 0; };
	if (dlg.DoModal() != IDOK)
		return;
	const CString name = dlg.m_title;
	NamedInfo n;
	n.name = name;
	n.memo = dlg.m_memo;
	if (!dlg.m_image.IsEmpty())
		n.image = CVideoLibrary::StoreImageCopy(dlg.m_image, L"studios");   // 이미지 보관소의 복사본으로 (원본을 옮겨도 유지)
	m_lib.collectionInfos.push_back(n);
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
	if (m_mode == MODE_COLLECTION)
	{
		m_catSelKind = CAT_VALUE;
		m_catSelValue = name;
		RebuildCategories();
		UpdateStatus();
	}
}

void CRuliTissueDlg::RenameSelectedCollection()
{
	// 컬렉션 편집: 제목 · 커버 · 메모
	if (m_mode != MODE_COLLECTION || m_catSelKind != CAT_VALUE || m_catSelValue.IsEmpty())
		return;
	int ci = m_lib.FindCollection(m_catSelValue);
	if (ci < 0)
	{
		NamedInfo info;   // 영상에만 적혀 있던 컬렉션 → 목록에 추가
		info.name = m_catSelValue;
		m_lib.collectionInfos.push_back(info);
		ci = static_cast<int>(m_lib.collectionInfos.size()) - 1;
	}
	const CString old = m_lib.collectionInfos[ci].name;
	CCollectionEditDlg dlg(this, L"컬렉션 편집");
	dlg.m_title = old;
	dlg.m_memo = m_lib.collectionInfos[ci].memo;
	dlg.m_image = m_lib.collectionInfos[ci].image;
	dlg.m_titleTaken = [this, ci](const CString& t) { const int o = m_lib.FindCollection(t); return o >= 0 && o != ci; };
	if (dlg.DoModal() != IDOK)
		return;
	if (dlg.m_title != old && !m_lib.RenameCollection(old, dlg.m_title))
	{
		AfxMessageBox(L"같은 제목의 컬렉션이 이미 있습니다.", MB_ICONINFORMATION);
		return;
	}
	NamedInfo& n = m_lib.collectionInfos[ci];
	n.memo = dlg.m_memo;
	if (dlg.m_image.IsEmpty())
		n.image.Empty();
	else if (dlg.m_image.CompareNoCase(n.image) != 0)
	{
		const CString copy = CVideoLibrary::StoreImageCopy(dlg.m_image, L"studios");   // 이미지 보관소의 복사본으로
		if (!copy.IsEmpty())
			n.image = copy;
	}
	m_lib.Save();
	m_catSelValue = n.name;
	if (!m_drill.IsEmpty())
	{
		// 컬렉션 영상 화면에서 편집 (위쪽 커버 · 정보 더블클릭): 제목이 바뀌었으면 화면도 그 이름으로
		m_drill = n.name;
		m_catValue = n.name;
		UpdateCollectionHeader();
		ApplyFilter();
		CRect client;
		GetClientRect(&client);
		LayoutControls(client.Width(), client.Height());   // 메모 길이에 맞춰 위쪽 높이
	}
	RebuildCategories();
}

bool CRuliTissueDlg::IsCollectionFavorite(const CString& name) const
{
	const int n = m_lib.FindCollection(name);
	return n >= 0 && m_lib.collectionInfos[n].favorite;
}

void CRuliTissueDlg::ToggleCollectionFavorite(const CString& name)
{
	int n = m_lib.FindCollection(name);
	if (n < 0)
	{
		NamedInfo info;
		info.name = name;
		m_lib.collectionInfos.push_back(info);
		n = static_cast<int>(m_lib.collectionInfos.size()) - 1;
	}
	m_lib.collectionInfos[n].favorite = !m_lib.collectionInfos[n].favorite;
	m_lib.Save();
	m_catSelKind = CAT_VALUE;
	m_catSelValue = m_lib.collectionInfos[n].name;
	RebuildCategories();   // 즐겨찾기가 앞으로 오도록 다시 정렬
}

void CRuliTissueDlg::OnCollectionAdd(UINT nID)
{
	const size_t k = nID - ID_COL_ADD_FIRST;
	const int item = m_ctxVideoItem;
	if (k >= m_ctxCollections.size() || item < 0 || item >= static_cast<int>(m_lib.items.size()) || IsItemOffline(item))
		return;
	CommitDetails();
	const CString name = m_ctxCollections[k];
	const bool wasPending = m_lib.items[item].pending;
	// 이미 들어 있으면(메뉴에 체크) 뺌, 아니면 넣음
	const bool in = m_lib.InCollection(m_lib.items[item], name);
	const bool changed = in ? m_lib.RemoveFromCollection(static_cast<size_t>(item), name)
	                        : m_lib.AddToCollection(static_cast<size_t>(item), name);
	if (!changed)
		return;
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
	CString note;
	note.Format(in ? L"컬렉션 '%s'에서 뺐습니다." : L"컬렉션 '%s'에 추가했습니다.", static_cast<LPCWSTR>(name));
	if (wasPending && !m_lib.items[item].pending)
		note += L" (임시 영상은 정식 등록)";
	MarkCategoriesDirty();
	if (m_mode == MODE_COLLECTION && !m_drill.IsEmpty())
	{
		ApplyFilter();   // 컬렉션 영상 화면: 뺀 영상은 목록에서 사라짐
		UpdateCollectionHeader();   // 영상 수 · 대표 커버
	}
	else
	{
		m_grid.Invalidate(FALSE);
		if (wasPending)
			UpdateStatus();
	}
	m_staticStatus.SetWindowText(note);
}

void CRuliTissueDlg::OnCollectionAddNew()
{
	const int item = m_ctxVideoItem;
	if (item < 0 || item >= static_cast<int>(m_lib.items.size()) || IsItemOffline(item))
		return;
	CommitDetails();
	CString name;
	if (!AskNewName(L"새 컬렉션", L"컬렉션 이름 (같은 이름이 있으면 그 컬렉션에 추가)", name))
		return;
	const bool wasPending = m_lib.items[item].pending;
	m_lib.AddToCollection(static_cast<size_t>(item), name);   // 없는 컬렉션이면 만듦
	if (!m_lib.Save())
		AfxMessageBox(L"라이브러리 파일을 저장하지 못했습니다.", MB_ICONWARNING);
	MarkCategoriesDirty();
	m_grid.Invalidate(FALSE);
	if (wasPending)
		UpdateStatus();
	m_staticStatus.SetWindowText(L"컬렉션 '" + name + L"'에 추가했습니다.");
}

void CRuliTissueDlg::OnCollectionRemove()
{
	const int item = m_ctxVideoItem;
	if (m_mode != MODE_COLLECTION || m_drill.IsEmpty() || m_catKind != CAT_VALUE ||
		item < 0 || item >= static_cast<int>(m_lib.items.size()) || IsItemOffline(item))
		return;
	CommitDetails();
	const CString name = m_catValue;
	if (!m_lib.RemoveFromCollection(static_cast<size_t>(item), name))
		return;
	m_lib.Save();
	MarkCategoriesDirty();
	ApplyFilter();   // 뺀 영상은 목록에서 사라짐
	UpdateCollectionHeader();
	m_staticStatus.SetWindowText(L"컬렉션 '" + name + L"'에서 뺐습니다.");
}

void CRuliTissueDlg::UpdateNamedActorStrip(int kind, const CString& name)
{
	if (!m_actorStrip.GetSafeHwnd())
		return;
	const bool was = m_namedActors;
	m_namedActors = (kind != 0);
	if (m_namedActors)
	{
		// 그 제작사 / 레이블 영상의 출연 배우 (출연 편수 많은 순, 같으면 이름 순)
		//  - 제작사: 그 제작사 영상 + 하위 레이블 영상 (레이블의 상위 제작사가 이 제작사)
		std::map<int, int> count;
		for (const VideoItem& v : m_lib.items)
		{
			bool hit = false;
			if (kind == 1)
			{
				hit = !v.studio.IsEmpty() && v.studio.CompareNoCase(name) == 0;
				if (!hit && !v.label.IsEmpty())
				{
					const int li = m_lib.FindLabel(v.label);
					hit = li >= 0 && m_lib.labelInfos[li].parent.CompareNoCase(name) == 0;
				}
			}
			else
				hit = !v.label.IsEmpty() && v.label.CompareNoCase(name) == 0;
			if (!hit)
				continue;
			std::set<int> seen;
			for (const CString& n : CVideoLibrary::SplitList(v.actors))
			{
				const int idx = m_lib.FindActorByAnyName(n);
				if (idx >= 0 && seen.insert(idx).second)
					++count[idx];
			}
		}
		std::vector<int> list;
		for (const auto& kv : count)
			list.push_back(kv.first);
		std::sort(list.begin(), list.end(), [&](int a, int b)
		{
			if (count[a] != count[b])
				return count[a] > count[b];
			return ::StrCmpLogicalW(m_lib.actors[a].name, m_lib.actors[b].name) < 0;
		});
		m_stripActors.swap(list);
		m_actorStrip.SetCount(static_cast<int>(m_stripActors.size()));
		m_actorStrip.Invalidate(FALSE);
	}
	if (was != m_namedActors && m_layoutReady)
	{
		CRect client;
		GetClientRect(&client);
		LayoutControls(client.Width(), client.Height());
	}
}

void CRuliTissueDlg::AutoSizeCatListColumns()
{
	// 제작사 [리스트] 열 폭: 목록 클라이언트 폭에 꽉 차게 (최소 폭 + 남는 폭은 비율대로, 좁으면 가로 스크롤)
	if (!m_listCat.GetSafeHwnd() || !StudioListView())
		return;
	CRect client;
	m_listCat.GetClientRect(&client);
	const int avail = client.Width();
	if (avail <= 0)
		return;
	struct Col { int idx; int minW; int weight; };
	const int logoSlot = DX(3) + m_catLogoW + DX(6);
	const Col cols[] = {
		{ CC_NAME,   logoSlot + DX(90), 4 },
		{ CC_PARENT, DX(70),  2 },
		{ CC_COUNT,  DX(40),  0 },
		{ CC_ACTORS, DX(40),  0 },
		{ CC_MEMO,   DX(80),  4 },
	};
	int minSum = 0, weightSum = 0;
	for (const Col& c : cols)
	{
		minSum += c.minW;
		weightSum += c.weight;
	}
	const int extra = (std::max)(0, avail - minSum);
	int given = 0, lastFlex = -1;
	std::vector<int> widths;
	for (size_t i = 0; i < _countof(cols); ++i)
	{
		int w = cols[i].minW;
		if (cols[i].weight > 0 && weightSum > 0)
		{
			const int add = extra * cols[i].weight / weightSum;
			w += add;
			given += add;
			lastFlex = static_cast<int>(i);
		}
		widths.push_back(w);
	}
	if (lastFlex >= 0)
		widths[lastFlex] += extra - given;
	m_listCat.SetRedraw(FALSE);
	bool changed = false;
	for (size_t i = 0; i < _countof(cols); ++i)
		if (m_listCat.GetColumnWidth(cols[i].idx) != widths[i])
		{
			m_listCat.SetColumnWidth(cols[i].idx, widths[i]);
			changed = true;
		}
	m_listCat.SetRedraw(TRUE);
	if (changed)
		m_listCat.Invalidate(FALSE);
}

void CRuliTissueDlg::UpdateCatSortArrows()
{
	CHeaderCtrl* header = m_listCat.GetHeaderCtrl();
	if (!header)
		return;
	const int sortCol = (CatSortCol() == 1) ? CC_COUNT : CC_NAME;
	const int n = header->GetItemCount();
	for (int i = 0; i < n; ++i)
	{
		HDITEM hd = {};
		hd.mask = HDI_FORMAT;
		header->GetItem(i, &hd);
		hd.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
		if (i == sortCol)
			hd.fmt |= CatSortAsc() ? HDF_SORTUP : HDF_SORTDOWN;
		header->SetItem(i, &hd);
	}
}

void CRuliTissueDlg::OnBnClickedStudioViewGrid() { SetStudioView(0); }

void CRuliTissueDlg::OnBnClickedStudioViewList() { SetStudioView(1); }

void CRuliTissueDlg::OnBnClickedStudioViewTree() { SetStudioView(2); }

void CRuliTissueDlg::SetStudioView(int mode)
{
	// 제작사 탭: [격자] / [리스트] / [계층] (레지스트리에 저장)
	mode = (mode >= 0 && mode <= 2) ? mode : 0;
	for (int i = 0; i < 3; ++i)
		if (m_studioViewBtns[i].GetSafeHwnd())
			m_studioViewBtns[i].SetChecked(i == mode);
	if (mode == m_studioView)
		return;
	m_studioView = mode;
	AfxGetApp()->WriteProfileInt(L"Settings", L"StudioView", mode);
	m_pageCat = 0;         // 리스트는 페이지 없음 · 격자로 돌아오면 첫 페이지
	UpdateLeftPane();      // 페이지당 개수 콤보 보이기 / 숨기기 + 다시 배치
	RebuildCategories();   // 줄 배치를 다시 (선택 유지)
	m_catGrid.ScrollToTop();   // 뷰 모드를 바꾸면 스크롤은 처음으로 (선택 위치로 따라가지 않음)
	m_catGrid.Invalidate(FALSE);
	LayoutStudioTree();
	if (StudioTreeActive() && m_studioTree.GetSafeHwnd())
	{
		m_studioTree.ScrollToStart();
		m_studioTree.SetFocus();
	}
	else if (StudioListView())
	{
		const int sel = m_listCat.GetNextItem(-1, LVNI_SELECTED);
		m_listCat.EnsureVisible(sel >= 0 ? sel : 0, FALSE);
		m_listCat.SetFocus();
	}
	else
		m_catGrid.SetFocus();
}

void CRuliTissueDlg::LayoutStudioTree()
{
	if (!m_studioTree.GetSafeHwnd() || !m_catGrid.GetSafeHwnd())
		return;
	if (!StudioTreeActive())
	{
		if (m_studioTree.IsWindowVisible())
			m_studioTree.ShowWindow(SW_HIDE);
		return;
	}
	CRect hc;
	m_catGrid.GetClientRect(&hc);
	const int top = (std::min)(static_cast<int>(hc.bottom), m_catGrid.HeaderHeight());   // 카드가 없어 격자 스크롤 없음
	const CRect want(hc.left, top, hc.right, (std::max)(top, static_cast<int>(hc.bottom)));
	CRect cur;
	m_studioTree.GetWindowRect(&cur);
	m_catGrid.ScreenToClient(&cur);
	if (cur != want)
		m_studioTree.MoveWindow(want, TRUE);
	if (!m_studioTree.IsWindowVisible())
		m_studioTree.ShowWindow(SW_SHOW);
}

void CRuliTissueDlg::RebuildStudioTree()
{
	// 제작사 [계층]: 지금 목록(m_catRows - 검색 · 조건 · 정렬 적용, 페이지 없이 전체)의 제작사를 상위 → 하위 트리로
	//  상위 제작사가 목록에 없으면(검색 · 조건으로 빠짐) 그 제작사가 맨 왼쪽
	if (!m_studioTree.GetSafeHwnd())
		return;
	if (!StudioTreeActive())
	{
		LayoutStudioTree();
		return;
	}
	std::vector<CStudioTreeView::Item> items;
	std::map<CString, int> indexOf;   // 소문자 이름 → items 번호
	for (size_t i = 0; i < m_catRows.size(); ++i)
	{
		if (m_catRows[i].kind != CAT_VALUE)
			continue;
		CStudioTreeView::Item it;
		it.row = static_cast<int>(i);
		it.name = m_catRows[i].value;
		CString k = it.name;
		k.MakeLower();
		indexOf[k] = static_cast<int>(items.size());
		items.push_back(it);
	}
	for (CStudioTreeView::Item& it : items)
	{
		const int si = m_lib.FindNamed(LIST_STUDIO, it.name);
		CString pk = (si >= 0) ? m_lib.studios[si].parent : CString();
		pk.Trim();
		pk.MakeLower();
		auto f = pk.IsEmpty() ? indexOf.end() : indexOf.find(pk);
		it.parent = (f != indexOf.end()) ? f->second : -1;
	}
	m_studioTree.SetItems(items);
	const int sel = m_listCat.GetNextItem(-1, LVNI_SELECTED);
	if (sel >= 0)
		m_studioTree.SetSelectedRow(sel, false);
	LayoutStudioTree();
}

void CRuliTissueDlg::ShowStudioTreeMenu(int row, CPoint screen)
{
	// [계층] 노드 오른쪽 클릭: 카드와 같은 메뉴 (빈곳 = 새 제작사 등)
	if (row < 0 || row >= static_cast<int>(m_catRows.size()))
	{
		ShowNewItemMenu(screen);
		return;
	}
	m_catOwner.GridSetSel(row);
	if (ShowCatCheckedMenu(row, screen))   // 체크한 노드: 체크한 항목 전용 메뉴
		return;
	CMenu menu;
	menu.CreatePopupMenu();
	menu.AppendMenu(MF_STRING, ID_ACTOR_SHOWVIDEOS, L"영상 보기\tEnter");
	menu.AppendMenu(MF_STRING, ID_ACTOR_EDIT, L"편집...\tF2");
	if (m_catRows[row].kind == CAT_VALUE)
	{
		menu.AppendMenu(MF_SEPARATOR);
		menu.AppendMenu(MF_STRING, ID_STUDIO_MERGE, L"다른 제작사와 병합...");
	}
	menu.SetDefaultItem(ID_ACTOR_SHOWVIDEOS);
	DarkMenu::Track(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, screen.x, screen.y, this);
}
