#include "pch.h"
#include "RuliTissueDlgShared.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// 메인 창 - 배치 · 색: 컨트롤 자리 잡기(LayoutControls · MoveCtrl), 화면 부품(상세 · 카드 목록 · 배우 목록 · 영상 목록) 만들기 · 보이기,
//  도구줄 배치, 스크롤바, 창 크기 · 위치 저장 / 복원, 테마 색 적용
//  (CRuliTissueDlg 를 주제별 .cpp 로 나눈 것 - 선언은 RuliTissueDlg.h)

int CRuliTissueDlg::DX(int dlu)
{
	CRect r(0, 0, dlu, 0);
	MapDialogRect(&r);
	return r.right;
}

int CRuliTissueDlg::DY(int dlu)
{
	CRect r(0, 0, 0, dlu);
	MapDialogRect(&r);
	return r.bottom;
}

void CRuliTissueDlg::MoveCtrl(UINT id, int x, int y, int w, int h)
{
	CWnd* p = GetDlgItem(id);
	if (!p)
		return;
	const CRect want(x, y, x + (std::max)(0, w), y + (std::max)(0, h));   // 이 창(메인) 클라이언트 좌표
	const HWND parentWnd = ::GetParent(p->GetSafeHwnd());
	const bool inPane = (parentWnd != GetSafeHwnd());   // 부품 창(영상 상세 등) 안의 컨트롤: 부품이 움직이면 같은 메인 좌표여도 다시 놓아야 함
	CRect before;
	p->GetWindowRect(&before);
	ScreenToClient(&before);
	auto it = m_ctrlRects.find(id);
	if (!inPane && it != m_ctrlRects.end() && it->second == want)
		return;   // 그대로면 옮기지도 다시 그리지도 않음 (카드 클릭 때 버튼 깜빡임 방지)
	if (inPane && before == want)
	{
		m_ctrlRects[id] = want;
		return;   // 부품 안: 실제 자리가 그대로면 건너뜀
	}
	CRect local = want;
	if (inPane)
		::MapWindowPoints(GetSafeHwnd(), parentWnd, reinterpret_cast<LPPOINT>(&local), 2);   // 메인 좌표 → 부품 좌표
	p->MoveWindow(local.left, local.top, local.Width(), local.Height(), FALSE);
	CRect after;
	p->GetWindowRect(&after);   // 콤보박스는 드롭다운 높이가 아닌 실제 높이
	ScreenToClient(&after);
	m_layoutDirty.push_back(before);
	m_layoutDirty.push_back(after);
	m_ctrlRects[id] = want;
}

void CRuliTissueDlg::CreateDetailPane()
{
	// 화면 부품 1단계 - 영상 상세 칸 (품번 ~ 태그): 영상 탭 · 배우 출연작 · 제작사 영상 화면에서만 보임
	//  위쪽 파일 이름 · 이미지 줄 · 미리보기와 아래 배우 카드 · 스크린샷 띠는 다른 탭도 함께 쓰므로 부품 밖에 둠
	//  값만 보관하는 숨긴 칸(IDC_EDIT_ACTORS 등)도 밖에 둠
	if (m_detailPane.GetSafeHwnd())
		return;
	if (!m_detailPane.Create(this, IDC_VIDEO_DETAIL_PANE))
		return;
	CRect c;
	GetClientRect(&c);
	m_detailPane.SetWindowPos(nullptr, 0, 0, c.Width(), c.Height(), SWP_NOZORDER | SWP_NOACTIVATE);   // 옮기는 동안 메인과 같은 좌표 (화면 위치 그대로) - 자리는 LayoutControls 가 잡음
	static const UINT ids[] = {
		IDC_STATIC_CODE_LBL, IDC_EDIT_CODE, IDC_BTN_COPYCODE, IDC_STATIC_CODE_SERIES,
		IDC_STATIC_TITLE_LBL, IDC_EDIT_TITLE,
		IDC_STATIC_RATING_LBL, IDC_COMBO_RATING, IDC_DROP_COUNTER, IDC_STATIC_PLAYINFO, IDC_BTN_SAVE,
		IDC_STATIC_RELEASE_LBL, IDC_DATE_RELEASE, IDC_COMBO_CENSOR,
		IDC_STATIC_ACTORS_LBL, IDC_ACTOR_CHIPS,
		IDC_STATIC_STUDIO_LBL, IDC_STUDIO_CHIPS, IDC_STUDIO_CARD,
		IDC_STATIC_LABEL_LBL, IDC_LABEL_CHIPS, IDC_LABEL_CARD,
		IDC_STATIC_SERIES_LBL, IDC_EDIT_SERIES,
		IDC_STATIC_TAGS_LBL, IDC_TAG_CHIPS,
	};
	for (UINT id : ids)
		if (CWnd* w = CDialogEx::GetDlgItem(id))
			m_detailPane.Adopt(w);
	m_detailPane.SetWindowPos(nullptr, 0, 0, 0, 0, SWP_NOZORDER | SWP_NOACTIVATE);   // 자리를 잡기 전에 보여도 다른 컨트롤을 가리지 않게 (LayoutControls 가 자리 · 크기를 잡음)
}

void CRuliTissueDlg::CreateCatPane()
{
	// 화면 부품 2단계 - 카드 목록 칸: 제작사 · 태그 · 컬렉션 목록 화면에서만 보임
	//  카드 격자(도구줄 · 제작사 [계층] 트리는 격자의 자식이라 함께 옮겨짐) + 제작사 [리스트] 목록
	//  직접 그린 스크롤바(CDarkScrollBar)는 메인 창의 자식으로 두고 화면 좌표로 따라감
	if (m_catPane.GetSafeHwnd())
		return;
	if (!m_catPane.Create(this, IDC_CARD_LIST_PANE))
		return;
	CRect c;
	GetClientRect(&c);
	m_catPane.SetWindowPos(nullptr, 0, 0, c.Width(), c.Height(), SWP_NOZORDER | SWP_NOACTIVATE);   // 옮기는 동안 메인과 같은 좌표 (화면 위치 그대로)
	static const UINT ids[] = { IDC_CAT_GRID, IDC_LIST_CATEGORY };
	for (UINT id : ids)
		if (CWnd* w = CDialogEx::GetDlgItem(id))
			m_catPane.Adopt(w);
	m_catPane.SetWindowPos(nullptr, 0, 0, 0, 0, SWP_NOZORDER | SWP_NOACTIVATE);   // 자리 · 크기는 LayoutControls 가 잡음
}

void CRuliTissueDlg::CreateActorPane()
{
	// 화면 부품 3단계 - 배우 목록 칸: 배우 탭 목록 화면에서만 보임 (배우 격자 - 도구줄 · [트리맵] 차트는 격자의 자식이라 함께 옮겨짐)
	//  오른쪽 배우 상세(m_actorPanel 등)는 부품 밖 그대로
	if (m_actorPane.GetSafeHwnd())
		return;
	if (!m_actorPane.Create(this, IDC_ACTOR_LIST_PANE))
		return;
	CRect c;
	GetClientRect(&c);
	m_actorPane.SetWindowPos(nullptr, 0, 0, c.Width(), c.Height(), SWP_NOZORDER | SWP_NOACTIVATE);   // 옮기는 동안 메인과 같은 좌표 (화면 위치 그대로)
	if (CWnd* w = CDialogEx::GetDlgItem(IDC_ACTOR_GRID))
		m_actorPane.Adopt(w);
	m_actorPane.SetWindowPos(nullptr, 0, 0, 0, 0, SWP_NOZORDER | SWP_NOACTIVATE);   // 자리 · 크기는 LayoutControls 가 잡음
}

void CRuliTissueDlg::CreateVideoPane()
{
	// 화면 부품 4단계 - 영상 목록 칸: 영상이 보이는 화면(영상 탭 · 배우 출연작 · 제작사 / 태그 / 컬렉션 영상 화면)에서만 보임
	//  영상 격자(도구줄 · 장르 칩 · 미리보기 재생 창은 격자의 자식이라 함께 옮겨짐) + [리스트] 목록 + [연도별]
	//  위쪽 [◀ 목록] 줄 · 배우 사진 / 커버 머리 영역은 부품 밖 (부품은 그 아래 목록 자리만)
	if (m_videoPane.GetSafeHwnd())
		return;
	if (!m_videoPane.Create(this, IDC_VIDEO_LIST_PANE))
		return;
	CRect c;
	GetClientRect(&c);
	m_videoPane.SetWindowPos(nullptr, 0, 0, c.Width(), c.Height(), SWP_NOZORDER | SWP_NOACTIVATE);   // 옮기는 동안 메인과 같은 좌표 (화면 위치 그대로)
	static const UINT ids[] = { IDC_GRID, IDC_LIST_VIDEOS, IDC_YEAR_VIEW };
	for (UINT id : ids)
		if (CWnd* w = CDialogEx::GetDlgItem(id))
			m_videoPane.Adopt(w);
	m_videoPane.SetWindowPos(nullptr, 0, 0, 0, 0, SWP_NOZORDER | SWP_NOACTIVATE);   // 자리 · 크기는 LayoutControls 가 잡음
}

void CRuliTissueDlg::FlushLayoutRedraw()
{
	// 직접 그린 스크롤바: 대상(격자 · 목록)이 옮겨지거나 크기가 바뀌면 바로 따라감
	//  (예전에는 50ms 타이머로만 맞춰서 창 크기를 바꾸는 동안 스크롤바 배경과 썸이 따로 보였음)
	for (CDarkScrollBar& sb : m_scrollBars)
	{
		if (sb.GetSafeHwnd())
		{
			sb.Sync();
			if (sb.IsWindowVisible())
				sb.RedrawWindow(nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW);
		}
	}
	if (m_layoutDirty.empty())
		return;
	CRgn rgn;
	rgn.CreateRectRgn(0, 0, 0, 0);
	for (const CRect& r : m_layoutDirty)
	{
		if (r.IsRectEmpty())
			continue;
		CRgn one;
		one.CreateRectRgnIndirect(&r);
		rgn.CombineRgn(&rgn, &one, RGN_OR);
	}
	m_layoutDirty.clear();
	RedrawWindow(nullptr, &rgn, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

int CRuliTissueDlg::LeftPaneWidth(int cx)
{
	// 모든 탭: 오른쪽 상세 정보 폭은 고정, 창 크기 변화는 왼쪽 격자가 받음
	const int m = DX(6), gap = DX(4);
	if (TagLikeMode())
		return (std::max)(DX(150), cx - 2 * m);   // 태그 · 컬렉션 탭: 상세 페이지 없이 격자가 전체 폭
	if (m_detailCollapsed)
		return (std::max)(DX(150), cx - 2 * m - DetailBarW());   // 상세 화면 접힘: 접기 바만 남기고 격자가 전체 폭
	const int avail = cx - 2 * m - gap - DetailBarW();   // 격자 | 접기 바 | 간격 | 상세 화면
	const int detailW = DX(280);
	return (std::max)(DX(150), avail - detailW);
}

const UINT* CRuliTissueDlg::ToolbarIds(int& count)
{
	static const UINT ids[] = {
		IDC_EDIT_SEARCH, IDC_COMBO_FILTER, IDC_COMBO_SORT, IDC_BTN_SORTDIR, IDC_STUDIO_VIEW_GRID, IDC_STUDIO_VIEW_LIST, IDC_STUDIO_VIEW_TREE, IDC_VIDEO_MODE_GRID, IDC_VIDEO_MODE_LIST, IDC_VIDEO_MODE_PACKAGE, IDC_VIDEO_MODE_WALL, IDC_VIDEO_MODE_LABEL, IDC_VIDEO_VIEW_H, IDC_VIDEO_VIEW_V, IDC_ACTOR_GENDER_ALL, IDC_ACTOR_GENDER_F, IDC_ACTOR_GENDER_M, IDC_ACTOR_VIEW_GRID, IDC_ACTOR_VIEW_TREEMAP, IDC_COMBO_TREEMAP_BASIS, IDC_GENRE_HIDE, IDC_GENRE_ALL, IDC_COMBO_PAGESIZE, IDC_ZOOM_SLIDER,
		IDC_PAGE_FIRST, IDC_PAGE_PREV, IDC_PAGE_N1, IDC_PAGE_N2, IDC_PAGE_N3, IDC_PAGE_N4, IDC_PAGE_N5, IDC_PAGE_NEXT, IDC_PAGE_LAST,
		IDC_STATIC_PAGEINFO, IDC_GENRE_CHIPS   // 장르 칩 줄도 격자의 자식으로 (빠져 있어서 대화상자 자식으로 남아 격자와 겹쳐 그려졌음)
	};
	count = _countof(ids);
	return ids;
}

void CRuliTissueDlg::SetToolbarHost(CVideoGrid* host)
{
	if (host == m_toolbarHost || !host || !host->GetSafeHwnd())
		return;
	CWnd* from = m_toolbarHost ? static_cast<CWnd*>(m_toolbarHost) : static_cast<CWnd*>(this);
	int n = 0;
	const UINT* ids = ToolbarIds(n);
	for (int i = 0; i < n; ++i)
	{
		HWND h = ::GetDlgItem(from->GetSafeHwnd(), ids[i]);
		if (h)
			::SetParent(h, host->GetSafeHwnd());   // 격자의 자식 → 카드와 함께 스크롤, 격자 밖으로 나가면 잘림
	}
	if (m_toolbarHost && m_toolbarHost->GetSafeHwnd())
		m_toolbarHost->SetHeaderHeight(0);   // 이전 격자는 머리 영역 없음
	m_toolbarHost = host;
}

int CRuliTissueDlg::LayoutListToolbar(int x, int y, int w)
{
	// 목록(격자) 머리 영역의 도구줄 (가운데 정렬, 격자 클라이언트 좌표 - 스크롤한 만큼 위로)
	//  1줄: [검색...] [정렬 ▾][▲▼] [페이지당 ▾] [화면별 버튼 묶음] [확대 ━●━]   (보이는 것만)
	//  2줄: [«] [<] [1] [2] [3] [4] [5] [>] [»]
	//  3줄: 1-250 / 1,251개 (6.9 TiB)
	if (!m_toolbarHost || !m_toolbarHost->GetSafeHwnd())
		return 0;
	const int gap = DX(4);
	const int rowH = DY(13), btnH = DY(14);
	const int scroll = m_toolbarHost->ScrollY();
	auto visible = [this](UINT id) { CWnd* c = GetDlgItem(id); return c && (c->GetStyle() & WS_VISIBLE); };
	auto place = [this, scroll](UINT id, int px, int py, int pw, int ph)
	{
		CWnd* c = GetDlgItem(id);
		if (!c)
			return;
		const CRect want(px, py - scroll, px + (std::max)(0, pw), py - scroll + (std::max)(0, ph));
		CRect cur;
		c->GetWindowRect(&cur);
		c->GetParent()->ScreenToClient(&cur);
		// 콤보는 드롭다운 높이를 따로 가지므로 위치 · 폭만 비교
		TCHAR cls[16] = {};
		::GetClassName(c->GetSafeHwnd(), cls, 16);
		const bool combo = (_tcsicmp(cls, _T("ComboBox")) == 0);
		if (cur.left == want.left && cur.top == want.top && cur.Width() == want.Width() && (combo || cur.Height() == want.Height()))
			return;   // 그대로면 옮기지 않음 (깜빡임 방지)
		c->MoveWindow(want, TRUE);
	};
	struct Item { UINT id; int w; int h; int dy; bool joinNext = false; };   // joinNext: 다음 칸과 붙임 (세그먼트 버튼)
	std::vector<Item> row1;
	// 순서 (보이는 것만): [검색][정렬 ▾][▲▼][페이지당 ▾] + 화면별 묶음 + [확대]
	//  영상 화면(영상 탭 · 배우 / 제작사 / 태그 / 컬렉션 영상): [장르숨김|전체][격자|리스트|패키지]
	//  배우 탭: [선택없음|여성만|남성만] · 제작사 탭: [격자|리스트] · 태그 탭: 없음
	row1.push_back({ IDC_EDIT_SEARCH, DX(150), rowH, 0 });
	if (visible(IDC_COMBO_SORT))   row1.push_back({ IDC_COMBO_SORT, DX(60), DY(120), 0, visible(IDC_BTN_SORTDIR) });   // [정렬 ▾][▲▼] 붙은 한 묶음
	if (visible(IDC_BTN_SORTDIR))
	{
		// 아이콘만 (오름차순 / 내림차순은 툴팁) - 콤보 칸과 같은 높이 · 같은 위치로 붙여 한 묶음처럼
		int sh = rowH;
		if (CWnd* sc = GetDlgItem(IDC_COMBO_SORT))
		{
			CRect r;
			sc->GetWindowRect(&r);   // 콤보는 창 높이 = 선택 칸 높이 (펼친 목록 제외)
			if (r.Height() > 0) sh = r.Height();
		}
		row1.push_back({ IDC_BTN_SORTDIR, sh * 12 / 10, sh, 0 });
	}
	if (visible(IDC_COMBO_PAGESIZE)) row1.push_back({ IDC_COMBO_PAGESIZE, DX(42), DY(120), 0 });
	if (visible(IDC_GENRE_HIDE)) row1.push_back({ IDC_GENRE_HIDE, btnH * 13 / 10, btnH, -DY(1) / 2, visible(IDC_GENRE_ALL) });   // 영상 화면 [장르숨김|전체] 붙은 한 묶음 (아이콘 버튼)
	if (visible(IDC_GENRE_ALL))  row1.push_back({ IDC_GENRE_ALL, btnH * 13 / 10, btnH, -DY(1) / 2 });
	if (visible(IDC_ACTOR_GENDER_ALL)) row1.push_back({ IDC_ACTOR_GENDER_ALL, btnH * 13 / 10, btnH, -DY(1) / 2, true });   // 배우 탭 [선택없음|여성만|남성만] 붙은 한 묶음 (아이콘 버튼)
	if (visible(IDC_ACTOR_GENDER_F))   row1.push_back({ IDC_ACTOR_GENDER_F, btnH * 13 / 10, btnH, -DY(1) / 2, true });
	if (visible(IDC_ACTOR_GENDER_M))   row1.push_back({ IDC_ACTOR_GENDER_M, btnH * 13 / 10, btnH, -DY(1) / 2 });
	if (visible(IDC_ACTOR_VIEW_GRID))    row1.push_back({ IDC_ACTOR_VIEW_GRID, btnH * 13 / 10, btnH, -DY(1) / 2, visible(IDC_ACTOR_VIEW_TREEMAP) });   // 배우 탭 [격자|트리맵] 붙은 한 묶음 (아이콘 버튼)
	if (visible(IDC_ACTOR_VIEW_TREEMAP)) row1.push_back({ IDC_ACTOR_VIEW_TREEMAP, btnH * 13 / 10, btnH, -DY(1) / 2 });
	if (visible(IDC_COMBO_TREEMAP_BASIS)) row1.push_back({ IDC_COMBO_TREEMAP_BASIS, DX(48), DY(60), 0 });   // 트리맵 기준 [용량 | 영상수]
	if (visible(IDC_STUDIO_VIEW_GRID)) row1.push_back({ IDC_STUDIO_VIEW_GRID, btnH * 13 / 10, btnH, -DY(1) / 2, visible(IDC_STUDIO_VIEW_LIST) });   // 제작사 탭 [격자|리스트] 붙은 한 묶음 (아이콘 버튼)
	if (visible(IDC_STUDIO_VIEW_LIST)) row1.push_back({ IDC_STUDIO_VIEW_LIST, btnH * 13 / 10, btnH, -DY(1) / 2, visible(IDC_STUDIO_VIEW_TREE) });
	if (visible(IDC_STUDIO_VIEW_TREE)) row1.push_back({ IDC_STUDIO_VIEW_TREE, btnH * 13 / 10, btnH, -DY(1) / 2 });
	{
		// 영상 [격자|리스트|패키지] 붙은 한 묶음 - 아이콘 버튼 (높이보다 조금 넓게)
		const int vw = btnH * 13 / 10;
		if (visible(IDC_VIDEO_MODE_GRID))    row1.push_back({ IDC_VIDEO_MODE_GRID, vw, btnH, -DY(1) / 2, true });
		if (visible(IDC_VIDEO_MODE_LIST))    row1.push_back({ IDC_VIDEO_MODE_LIST, vw, btnH, -DY(1) / 2, true });
		if (visible(IDC_VIDEO_MODE_PACKAGE)) row1.push_back({ IDC_VIDEO_MODE_PACKAGE, vw, btnH, -DY(1) / 2, visible(IDC_VIDEO_MODE_WALL) });
		if (visible(IDC_VIDEO_MODE_WALL))    row1.push_back({ IDC_VIDEO_MODE_WALL, vw, btnH, -DY(1) / 2, visible(IDC_VIDEO_MODE_LABEL) });
		if (visible(IDC_VIDEO_MODE_LABEL))   row1.push_back({ IDC_VIDEO_MODE_LABEL, vw, btnH, -DY(1) / 2 });
	}
	if (visible(IDC_VIDEO_VIEW_H)) row1.push_back({ IDC_VIDEO_VIEW_H, DX(28), btnH, -DY(1) / 2, visible(IDC_VIDEO_VIEW_V) });   // 예전 [가로|세로] (지금은 늘 숨김)
	if (visible(IDC_VIDEO_VIEW_V)) row1.push_back({ IDC_VIDEO_VIEW_V, DX(28), btnH, -DY(1) / 2 });
	if (visible(IDC_ZOOM_SLIDER)) row1.push_back({ IDC_ZOOM_SLIDER, DX(56), btnH, 0 });   // 영상 [리스트] 보기에서는 숨김
	int total = 0;
	for (const Item& it : row1)
		total += it.w + (it.joinNext ? 0 : gap);
	total -= gap;
	// 폭이 모자라면 검색 칸을 줄임
	if (total > w)
	{
		const int cut = (std::min)(row1[0].w - DX(60), total - w);
		row1[0].w -= cut;
		total -= cut;
	}
	int cx = x + (std::max)(0, (w - total) / 2);
	for (const Item& it : row1)
	{
		place(it.id, cx, y + it.dy, it.w, it.h);
		cx += it.w + (it.joinNext ? 0 : gap);
	}
	int yy = y + btnH + gap;

	// 페이지 버튼 + 개수 · 용량 줄 ([레이블] 보기: 둘 다 숨기고 자리도 비우지 않음)
	if (!VideoLabelActive())
	{
		const int pw = DX(18);
		int shown = 0;
		for (int i = 0; i < _countof(m_pageButtons); ++i)
			if (visible(IDC_PAGE_FIRST + i)) ++shown;
		const int pgTotal = shown * pw + (std::max)(0, shown - 1) * 2;
		int px = x + (std::max)(0, (w - pgTotal) / 2);
		for (int i = 0; i < _countof(m_pageButtons); ++i)
		{
			if (!visible(IDC_PAGE_FIRST + i))
				continue;
			place(IDC_PAGE_FIRST + i, px, yy, pw, btnH);
			px += pw + 2;
		}
		yy += btnH + gap / 2;
		place(IDC_STATIC_PAGEINFO, x, yy, w, DY(9));
		yy += DY(9) + gap;
	}
	// 장르(태그) 칩 줄: 페이지 정보 아래 ~ 카드 위 (폭이 모자라면 여러 줄, 줄마다 가운데 정렬)
	if (visible(IDC_GENRE_CHIPS) && m_genreBar.GetSafeHwnd())
	{
		const int side = DX(6);
		const int cw = (std::max)(DX(60), w - side * 2);
		const int ch = m_genreBar.CalcHeight(cw);
		yy += gap / 2;
		place(IDC_GENRE_CHIPS, x + side, yy, cw, ch);
		m_genreBar.Invalidate(FALSE);   // 크기가 같아도 칩 배치(CalcHeight)가 바뀌었을 수 있음
		m_genreBarH = ch;
		yy += ch + gap;
	}
	else
		m_genreBarH = -1;
	return yy - y;
}

void CRuliTissueDlg::LayoutControls(int cx, int cy)
{
	if (!m_layoutReady || cx <= 0 || cy <= 0)
		return;

	const int m = DX(6), gap = DX(4);
	const int btnH = DY(14), rowH = DY(13);

	if (m_mode != MODE_STUDIO)
	{
		// 제작사 탭 상세 전용 컨트롤은 다른 탭에서 숨김 (태그 탭은 상세 영역 배치 전에 끝나므로 여기서)
		if (m_editNamedMemo.GetSafeHwnd()) m_editNamedMemo.ShowWindow(SW_HIDE);
		if (m_labelStrip.GetSafeHwnd() && !IsActorGridMode()) m_labelStrip.ShowWindow(SW_HIDE);   // 배우 상세는 아래에서 정함
		if (m_namedLinks.GetSafeHwnd()) m_namedLinks.ShowWindow(SW_HIDE);
	}

	// 상단 도구줄: [영상][배우][제작사][태그] 토글 버튼 (붙여서) → [폴더 추가] ...
	int x = m, y = m;
	const int radioH = btnH;
	MoveCtrl(IDC_BTN_HOME,     x, y, DX(46), radioH);  x += DX(46) + 2;   // [홈] (맨 왼쪽)
	MoveCtrl(IDC_RADIO_VIDEO,  x, y, DX(52), radioH);  x += DX(52) + 2;   // 아이콘 자리만큼 넓게
	MoveCtrl(IDC_RADIO_ACTOR,  x, y, DX(52), radioH);  x += DX(52) + 2;
	MoveCtrl(IDC_RADIO_STUDIO, x, y, DX(60), radioH);  x += DX(60) + 2;
	MoveCtrl(IDC_RADIO_TAG,    x, y, DX(52), radioH);  x += DX(52) + 2;
	MoveCtrl(IDC_RADIO_COLLECTION, x, y, DX(60), radioH);  x += DX(60) + gap * 3;
	MoveCtrl(IDC_BTN_ADDFOLDER,    x, y, DX(55), btnH);  x += DX(55) + gap;   // [폴더 관리] (예전 [폴더 추가] [폴더 제거] 를 합침)
	if (CWnd* rm = GetDlgItem(IDC_BTN_REMOVEFOLDER))
		if (rm->IsWindowVisible()) rm->ShowWindow(SW_HIDE);
	MoveCtrl(IDC_BTN_REFRESH,      x, y, DX(50), btnH);  x += DX(50) + gap;
	MoveCtrl(IDC_BTN_RESCAN,       x, y, DX(40), btnH);  x += DX(40) + gap;
	MoveCtrl(IDC_BTN_ACTORS,       x, y, DX(50), btnH);  x += DX(50) + gap;
	MoveCtrl(IDC_BTN_TOOLS,        x, y, DX(50), btnH);  x += DX(50) + gap * 3;   // [관리 도구 ▾] (유틸리티)
	// 검색 / 별점 / 정렬 / 페이지 / 확대는 각 탭 목록 위 도구줄로 옮김 (LayoutListToolbar)
	// 설정 (톱니바퀴): 오른쪽 위 고정, 정사각형
	{
		const int side = DY(14);
		MoveCtrl(IDC_BTN_SETTINGS, cx - m - side, y, side, side);
	}

	// 하단 버튼줄
	const int by = cy - m - btnH;
	x = m;
	MoveCtrl(IDC_BTN_OPENDEFAULT, x, by, DX(76), btnH);  x += DX(76) + gap;
	const UINT bottomIds[] = { IDC_BTN_DELETE, IDC_BTN_EXPLORER, IDC_BTN_OPENDB, IDC_BTN_APPLYDB, IDC_BTN_EXPORTTXT };
	const int bw = DX(62);
	for (UINT id : bottomIds)
	{
		MoveCtrl(id, x, by, bw, btnH);
		x += bw + gap;
	}
	MoveCtrl(IDC_STATIC_STATUS, x + gap, by + DY(3), cx - m - x - gap, DY(9));

	// 가운데 영역: 왼쪽 (분류 목록 +) 동영상 목록 / 오른쪽 이미지 + 상세 (탭 버튼 줄이 맨 위 줄로 올라가 바로 아래부터)
	const int top = y + btnH + DY(4);
	const int bottom = by - gap;
	const int leftW = LeftPaneWidth(cx);
	// 격자(목록) 영역 x: 상세 화면이 오른쪽(기본)이면 왼쪽 끝, 왼쪽이면 오른쪽 끝 (설정 창, m_detailLeft)
	const int lx = (m_detailLeft && !TagLikeMode()) ? (cx - m - leftW) : m;
	CRect gridRc;   // 영상 격자 자리 (연도별 보기에서 나눠 씀)
	CRect catRc;    // 제작사 · 태그 격자 자리 (제작사 [리스트]: 도구줄 + 목록으로 나눠 씀)
	// 목록 부품(카드 · 배우 · 영상): 먼저 자리를 잡고 안의 격자 · 목록을 놓음 (MoveCtrl 이 메인 좌표 → 부품 좌표로 바꿈)
	auto placeListPane = [this](CForwardPane& pane, const CRect& want)
	{
		if (!pane.GetSafeHwnd())
			return;
		CRect cur;
		pane.GetWindowRect(&cur);
		ScreenToClient(&cur);
		if (cur == want)
			return;
		m_layoutDirty.push_back(cur);
		m_layoutDirty.push_back(want);
		pane.SetWindowPos(nullptr, want.left, want.top, want.Width(), want.Height(), SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
	};
	if (m_mode != MODE_VIDEO)
	{
		// 배우 격자 / 스튜디오·태그 목록 (검색 · 정렬 · 페이지 도구줄은 격자 머리 영역 - 함께 스크롤)
		const bool drillView = !m_drill.IsEmpty();
		int lt = drillView ? top + btnH + gap : top;   // 영상 화면은 [◀ 목록] 줄 아래
		if (DrillHeaderShown() && m_drillPanel.GetSafeHwnd())
		{
			// 배우 출연작 화면: [◀ 배우 목록] 줄 아래 왼쪽 배우 사진(3:4) + 오른쪽 배우 정보 (스크롤해도 고정)
			const int photoH0 = DY(150);
			const int photoW = photoH0 * 3 / 4;
			const int panelW = (std::max)(DX(80), leftW - photoW - gap * 2);
			const int headerH = (std::max)(photoH0, (std::min)(m_drillPanel.CalcHeight(panelW), DY(190)));
			MoveCtrl(IDC_DRILL_PHOTO, lx, lt, photoW, photoH0);
			MoveCtrl(IDC_DRILL_PANEL, lx + photoW + gap * 2, lt, panelW, headerH);
			lt += headerH + gap;
		}
		else if (NamedHeaderShown() && m_colInfo.GetSafeHwnd())
		{
			// 컬렉션 · 제작사(레이블) 영상 화면: [◀ 목록] 줄 아래 왼쪽 커버 · 로고(16:9) + 오른쪽 제목 · 정보 · 메모 (+ 하위 레이블 이미지) (스크롤해도 고정)
			const int coverH = DY(100);
			const int coverW = coverH * 16 / 9;
			const int panelW = (std::max)(DX(80), leftW - coverW - gap * 2);
			m_colInfo.SetFitHeight(coverH);   // 아래 칸(상위 · 하위 제작사 등)의 아래 끝 = 커버 · 로고 아래 끝
			const int headerH = (std::max)(coverH, (std::min)(m_colInfo.CalcHeight(panelW), DY(200)));
			MoveCtrl(IDC_COL_HDR_COVER, lx, lt, coverW, coverH);
			MoveCtrl(IDC_COL_HDR_INFO, lx + coverW + gap * 2, lt, panelW, headerH);
			lt += headerH + gap;
		}
		catRc = CRect(lx, lt, lx + leftW, bottom);
		placeListPane(m_catPane, catRc);     // 카드 목록 부품: 목록 자리 전체
		placeListPane(m_actorPane, catRc);   // 배우 목록 부품: 같은 자리
		MoveCtrl(IDC_ACTOR_GRID, lx, lt, leftW, bottom - lt);
		if (!StudioListView())   // 제작사 [리스트]는 아래 도구줄 배치 뒤에 (격자 = 도구줄 높이만, 그 아래 목록)
		{
			MoveCtrl(IDC_LIST_CATEGORY, lx, lt, leftW, bottom - lt);
			MoveCtrl(IDC_CAT_GRID, lx, lt, leftW, bottom - lt);
		}
		if (!StudioListView())   // 제작사 [리스트]는 AutoSizeCatListColumns (아래 도구줄 배치 뒤)
		{
			const int countW = DX(40);
			const int nameW = (std::max)(DX(60), (leftW - countW) * 40 / 100);
			m_listCat.SetColumnWidth(0, nameW);
			m_listCat.SetColumnWidth(1, countW);
			m_listCat.SetColumnWidth(2, (std::max)(DX(40), leftW - nameW - countW - ::GetSystemMetrics(SM_CXVSCROLL) - 6));
		}

		// 영상 보기 (위에 [◀ 목록] 줄)
		MoveCtrl(IDC_BTN_ACTOR_BACK, lx, top, DX(70), btnH);
		MoveCtrl(IDC_STATIC_ACTOR_TITLE, lx + DX(74), top + DY(3), leftW - DX(74), DY(9));
		{
			// 배우 출연작 화면: [◀ 배우 목록] 바로 오른쪽에 [격자|연도별] (간격 없이 붙인 아이콘 버튼 한 묶음)
			//  (배우 출연작 화면은 제목 글자를 숨기고 배우 머리 영역을 쓰므로 제목 자리와 겹치지 않음)
			const int vbw = btnH * 13 / 10;
			const int vx = lx + DX(70) + DX(4);
			MoveCtrl(IDC_DRILL_VIEW_GRID, vx, top, vbw, btnH);
			MoveCtrl(IDC_DRILL_VIEW_YEAR, vx + vbw, top, vbw, btnH);
		}
		gridRc = CRect(lx, lt, lx + leftW, bottom);
		placeListPane(m_videoPane, gridRc);   // 영상 목록 부품: 위쪽 정보(사진 · 커버) 아래 목록 자리
		MoveCtrl(IDC_LIST_VIDEOS, lx, lt, leftW, bottom - lt);
		MoveCtrl(IDC_GRID, lx, lt, leftW, bottom - lt);
	}
	else
	{
		placeListPane(m_videoPane, CRect(lx, top, lx + leftW, bottom));   // 영상 탭: 목록 자리 전체
		MoveCtrl(IDC_LIST_VIDEOS, lx, top, leftW, bottom - top);
		MoveCtrl(IDC_GRID, lx, top, leftW, bottom - top);
	}
	// 목록 도구줄: 지금 보이는 격자의 머리 영역으로 (카드와 함께 스크롤)
	{
		CVideoGrid* host = IsActorGridMode() ? &m_actorGrid : (IsCategoryListMode() ? &m_catGrid : &m_grid);
		SetToolbarHost(host);
		if (host->GetSafeHwnd())
		{
			CRect hc;
			host->GetClientRect(&hc);
			const int tbH = LayoutListToolbar(0, gap, hc.Width());
			host->SetHeaderHeight(tbH + gap);
			if (host == &m_actorGrid)
				LayoutTreemap();   // 배우 [트리맵]: 도구줄 아래 전체
			if (host == &m_catGrid)
				LayoutStudioTree();   // 제작사 [계층]: 도구줄 아래 전체
			// 제작사 [리스트] 보기: 격자는 도구줄 높이만, 그 아래 전체를 목록(스프레드시트)으로 (영상 [리스트]와 같음)
			if (StudioListView() && host == &m_catGrid)
			{
				const CRect gr = catRc;
				const int edge = ::GetSystemMetrics(SM_CYEDGE) * 2;   // 격자의 WS_EX_CLIENTEDGE 테두리
				const int headH = (std::min)(static_cast<int>(gr.Height()), tbH + gap + edge);
				MoveCtrl(IDC_CAT_GRID, gr.left, gr.top, gr.Width(), headH);
				MoveCtrl(IDC_LIST_CATEGORY, gr.left, gr.top + headH, gr.Width(), (std::max)(0, static_cast<int>(gr.Height()) - headH));
				AutoSizeCatListColumns();
			}
			// 영상 탭 [리스트] 보기: 격자는 도구줄 높이만, 그 아래 전체를 목록(스프레드시트)으로
			if (VideoListActive() && host == &m_grid)
			{
				// 영상 탭은 맨 위부터, 배우 · 제작사 · 태그 · 컬렉션 영상 화면은 위쪽 정보(사진 · 커버 등) 아래부터
				const int gTop = gridRc.IsRectEmpty() ? top : static_cast<int>(gridRc.top);
				const int edge = ::GetSystemMetrics(SM_CYEDGE) * 2;   // 격자의 WS_EX_CLIENTEDGE 테두리
				const int headH = (std::min)(bottom - gTop, tbH + gap + edge);
				MoveCtrl(IDC_GRID, lx, gTop, leftW, headH);
				MoveCtrl(IDC_LIST_VIDEOS, lx, gTop + headH, leftW, (std::max)(0, bottom - gTop - headH));
				AutoSizeListColumns();   // 목록 폭에 맞춰 열 폭
			}
		}
	}
	// 배우 출연작 [연도별]: 격자(도구줄 포함)는 숨기고 그 자리 전체를 연도별 보기로
	if (YearViewActive() && m_yearView.GetSafeHwnd() && !gridRc.IsRectEmpty())
	{
		MoveCtrl(IDC_YEAR_VIEW, gridRc.left, gridRc.top, gridRc.Width(), gridRc.Height());
		m_yearView.SetCardSize(YearCardW(), YearCardH());
	}

	// 상세 화면 접기 바: 격자 바로 옆 (상세 화면 쪽), 위아래는 가운데 영역 전체 (태그 · 컬렉션 목록은 상세 화면이 없어 숨김)
	if (m_detailBar.GetSafeHwnd())
	{
		if (TagLikeMode())
		{
			if (m_detailBar.IsWindowVisible())
				m_detailBar.ShowWindow(SW_HIDE);
		}
		else
		{
			const int bx = m_detailLeft ? (lx - DetailBarW()) : (lx + leftW);
			m_detailBar.SetWindowPos(nullptr, bx, top, DetailBarW(), bottom - top, SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
		}
	}

	if (TagLikeMode())
	{
		// 태그 · 컬렉션 탭: 오른쪽 상세 페이지(이미지 + 정보) 없음
		FlushLayoutRedraw();
		return;
	}

	// 상세 화면: 오른쪽(기본) / 왼쪽 (설정 창), 접기 바 다음 간격 뒤
	int rx = m_detailLeft ? m : (m + leftW + DetailBarW() + gap);
	int rw = cx - 2 * m - gap - DetailBarW() - leftW;
	if (m_detailCollapsed)
	{
		// 접힘: 상세 화면 컨트롤은 크기는 그대로 두고 창 밖으로 (보이기 / 숨기기 처리를 건드리지 않음)
		rw = DX(280);
		rx = m_detailLeft ? (-rw - DX(2000)) : (cx + DX(2000));
	}
	// 상세 정보(편집 칸)는 영상 탭에서만 표시, 다른 탭은 이미지 + 이름/정보 두 줄만
	const bool showDetail = ShowVideoDetail();   // 영상 탭 + 배우 출연작 · 제작사 영상 화면
	// 태그 칩이 여러 줄이면 그만큼 상세 영역을 늘림 (이미지가 줄어듦)
	const int lblW0 = DX(37);   // 라벨 폭 ("스튜디오" 가 잘리지 않게, 상세 글꼴 +1pt)
	// 상세 글꼴(+1pt)에 맞춘 줄 높이 / 라벨 높이
	const int dRowH = (std::max)(rowH, m_detailTmH + 8);          // 품번 · 발매일 등 한 줄 칸
	const int lblH = (std::max)(DY(9), m_detailTmH + 2);          // 라벨 높이
	const int nameStep = (std::max)(DY(11), lblH + 2);            // 파일 이름 줄
	const int imgStep = (std::max)(DY(16), lblH + 6);             // 이미지 줄 ([이미지 검색/변경])
	const int lblOff = (dRowH - lblH) / 2;                        // 한 줄 칸 옆 라벨 세로 위치
	const int chipLblOff = (std::max)(0, (m_detailTmH + 14 - lblH) / 2);   // 칩 첫 줄 옆 라벨 세로 위치
	// 줄 사이 세로 여백: 예전 DY(4) 에서 4pt 줄임 (2pt + 2pt, 최소 1픽셀)
	int vGap = DY(4);
	{
		CClientDC gdc(this);
		const int pt2 = static_cast<int>(std::lround(4.0 * (std::max)(1, gdc.GetDeviceCaps(LOGPIXELSY)) / 72.0));
		vGap = (std::max)(1, DY(4) - pt2);
	}
	const int chipsH = (showDetail && m_tagChips.GetSafeHwnd())
		? (std::max)(rowH, m_tagChips.CalcHeight(rw - lblW0)) : rowH;
	const int actorChipsH = (showDetail && m_actorChips.GetSafeHwnd())
		? (std::max)(rowH, m_actorChips.CalcHeight(rw - lblW0)) : rowH;
	const int studioChipsH = (showDetail && m_studioChips.GetSafeHwnd())
		? (std::max)(rowH, m_studioChips.CalcHeight(rw - lblW0)) : rowH;
	const int labelChipsH = (showDetail && m_labelChips.GetSafeHwnd())
		? (std::max)(rowH, m_labelChips.CalcHeight(rw - lblW0)) : rowH;
	const int seriesChipsH = (showDetail && m_seriesChips.GetSafeHwnd())
		? (std::max)(rowH, m_seriesChips.CalcHeight(rw - lblW0)) : rowH;
	// 배우 카드 높이: 제작사 탭(출연 배우 띠)은 제작 당시 나이 줄을 뺀 높이
	if (m_actorStrip.GetSafeHwnd() && m_stripCardH > 0)
	{
		const int wantH = StripShowsAge() ? m_stripCardH : m_stripCardH - StripAgeH();
		if (wantH != m_stripCardCurH)
		{
			m_stripCardCurH = wantH;
			m_actorStrip.SetCardSize(m_stripCardW, m_stripCardCurH, DX(4));
		}
	}
	const int stripH = ((VideoStripShown() || ShotStripShown()) && m_actorStrip.GetSafeHwnd()) ? m_actorStrip.CalcHeight() : 0;   // 태그 아래 배우 카드 (영상 탭 + 제작사 영상 화면) / 스크린샷 (+ 배우 출연작 화면)
	// 제작사 탭 상세(제작사 선택): 정보 줄 아래 하위 레이블 카드 (여러 줄, 오른쪽 영역 높이의 절반까지)
	int labelStripH = 0;
	if (!showDetail && m_mode == MODE_STUDIO && !IsActorGridMode() && m_labelStrip.GetSafeHwnd() && !m_stripForActor && !m_stripLabels.empty())   // 하위 레이블 · 상위 제작사 카드
		labelStripH = (std::min)(m_labelStrip.CalcWrapHeight(rw), (std::max)(0, (bottom - top) / 2));
	// 배우 상세: 배우 정보 패널 아래 출연작의 제작사 / 레이블 카드 (여러 줄 - 3줄까지 보이고, 4줄 이상이면 세로 스크롤)
	if (IsActorGridMode() && m_labelStrip.GetSafeHwnd() && m_stripForActor && !m_stripLabels.empty())
		labelStripH = (std::min)(m_labelStrip.CalcWrapHeight(rw), m_labelStrip.RowsHeight(3));
	// 제작사 탭 상세(제작사 · 레이블 선택): 정보 줄 아래 링크 줄 (링크가 있을 때만)
	const int namedLinksH = (!showDetail && m_mode == MODE_STUDIO && !IsActorGridMode() && m_namedLinks.GetSafeHwnd() && m_namedLinks.HasUrls())
		? DY(14) * 21 / 20 + 4 : 0;   // 아이콘 = 높이 - 4px = 예전(DY(14) 의 70%)의 1.5배
	// 제작사 탭 상세(제작사 · 레이블 선택): 정보 줄 아래 메모 칸 (약 4줄)
	const int namedMemoH = (!showDetail && m_mode == MODE_STUDIO && !IsActorGridMode() && m_editNamedMemo.GetSafeHwnd() && m_memoKind != 0)
		? DY(40) : 0;
	// 제작사 탭 상세(제작사 · 레이블): 맨 아래 출연 배우 카드 (가로 한 줄, 하위 레이블이 있으면 레이블 카드 아래)
	const int namedActorH = (!showDetail && m_mode == MODE_STUDIO && !IsActorGridMode() && m_actorStrip.GetSafeHwnd() && m_namedActors)
		? m_actorStrip.CalcHeight() : 0;
	// 제목 칸 높이: 글꼴 4줄 + 테두리 / 여백
	int titleH = rowH;
	if (showDetail && m_editTitle.GetSafeHwnd())
	{
		CClientDC tdc(&m_editTitle);
		CFont* old = tdc.SelectObject(m_editTitle.GetFont());
		TEXTMETRIC tm = {};
		tdc.GetTextMetrics(&tm);
		tdc.SelectObject(old);
		titleH = (std::max)(rowH, static_cast<int>(tm.tmHeight) * 4 + 8);
	}
	const int detailH = showDetail ? DY(116) + (nameStep - DY(11)) + (imgStep - DY(16)) + 3 * (dRowH - rowH) - 7 * (DY(4) - vGap) + (titleH - rowH) + ((m_studioCard.GetSafeHwnd() ? m_studioCardH + 2 : studioChipsH) - rowH) + (m_labelCard.GetSafeHwnd() ? m_studioCardH + 2 + vGap : 0) + chipsH + actorChipsH + (dRowH + vGap) + (stripH > 0 ? stripH + gap : 0)   // (dRowH + vGap) = 시리즈 줄   // 파일 / 이미지 / 품번 / 제목 / 별점 / 발매일 / 배우 / 스튜디오 / 태그 (메모 칸 삭제 → 이미지가 커짐)
		: ((IsActorGridMode() && m_actorPanel.GetSafeHwnd()) ? m_actorPanel.CalcHeight(rw) + (labelStripH > 0 ? labelStripH + gap : 0) : DY(26) + (namedLinksH > 0 ? namedLinksH : 0) + (namedMemoH > 0 ? namedMemoH + gap : 0) + (labelStripH > 0 ? labelStripH + gap : 0) + (namedActorH > 0 ? namedActorH + gap : 0));   // 배우 격자: [별점] 줄 추가   // [별칭] 줄은 배우 칩에 합침
	const int previewBottom = (std::max)(top + DY(60), bottom - detailH - gap);
	MoveCtrl(IDC_PREVIEW, rx, top, rw, previewBottom - top);

	const int lblW = lblW0;    // 라벨 폭 ("스튜디오" 가 잘리지 않게, lblW0 과 같게)
	const int infoX = showDetail ? lblW : 0;   // 다른 탭은 [파일] 글자 없이 왼쪽부터
	int dy = previewBottom + gap;
	MoveCtrl(IDC_STATIC_NAME_LBL, rx, dy + DY(2), lblW, showDetail ? lblH : DY(9));
	if (showDetail)
	{
		// 영상: 파일 이름 줄 오른쪽(= [이미지 검색][이미지 변경] 버튼 위)에 fps / 해상도
		const int cbw = DX(54);
		// fps / 해상도 칸은 글자 폭만큼만 차지 (파일 이름이 최대한 보이게)
		const int needW = m_mediaInfo.GetSafeHwnd() ? m_mediaInfo.NeededWidth() : 0;
		const int infoW = (std::min)(needW, cbw * 3 + DX(3));   // 재생 시간 · fps · 해상도 (최대 버튼 3개 폭)
		const int nameGap = (infoW > 0) ? DX(6) : 0;
		MoveCtrl(IDC_STATIC_NAME, rx + infoX, dy + DY(2), rw - infoX - infoW - nameGap, lblH);
		MoveCtrl(IDC_MEDIA_INFO, rx + rw - infoW, dy, infoW, DY(11));
	}
	else
		MoveCtrl(IDC_STATIC_NAME, rx + infoX, dy + DY(2), rw - infoX, DY(9));
	dy += showDetail ? nameStep : DY(11);
	if (showDetail)
	{
		// 영상: 이미지 줄 오른쪽에 [이미지 변경...]
		const int cbw = DX(54);
		MoveCtrl(IDC_STATIC_IMAGE, rx + infoX, dy + DY(2), rw - infoX - cbw * 2 - DX(7), lblH);
		MoveCtrl(IDC_BTN_SEARCHIMAGE, rx + rw - cbw * 2 - DX(3), dy + 4, cbw, DY(13));   // [이미지 검색] [이미지 변경] 4픽셀 아래로
		MoveCtrl(IDC_BTN_CHANGEIMAGE, rx + rw - cbw, dy + 4, cbw, DY(13));
		dy += imgStep;
	}
	else
	{
		MoveCtrl(IDC_STATIC_IMAGE, rx + infoX, dy + DY(2), rw - infoX, DY(9));
		dy += DY(14);
	}
	if (IsActorGridMode() && m_actorPanel.GetSafeHwnd())
	{
		// 배우 상세: 이름 줄 / 정보 줄 대신 패널 (미리보기 바로 아래부터)
		const int py = previewBottom + gap;
		const int stripSpace = (labelStripH > 0) ? labelStripH + gap : 0;
		MoveCtrl(IDC_ACTOR_PANEL, rx, py, rw, (std::max)(0, bottom - py - stripSpace));
		if (m_labelStrip.GetSafeHwnd())
		{
			if (labelStripH > 0)
				MoveCtrl(IDC_LABEL_STRIP, rx, bottom - labelStripH, rw, labelStripH);   // 패널 아래 제작사 / 레이블 카드
			m_labelStrip.ShowWindow(labelStripH > 0 ? SW_SHOW : SW_HIDE);
		}
	}
	// 제작사 탭 상세: 이름 → (정보 줄) → 링크 → 하위 레이블 카드 → 메모 순
	if (m_namedLinks.GetSafeHwnd())
	{
		if (namedLinksH > 0)
		{
			MoveCtrl(IDC_NAMED_LINKS, rx, dy, rw, namedLinksH);   // 정보 줄 아래 링크 아이콘
			m_namedLinks.Invalidate(FALSE);
			dy += namedLinksH;
		}
		m_namedLinks.ShowWindow(namedLinksH > 0 ? SW_SHOW : SW_HIDE);
	}
	if (m_labelStrip.GetSafeHwnd() && !IsActorGridMode())
	{
		if (labelStripH > 0)
		{
			MoveCtrl(IDC_LABEL_STRIP, rx, dy + gap / 2, rw, labelStripH);   // 정보 줄 아래 레이블 카드
			dy += labelStripH + gap;
		}
		m_labelStrip.ShowWindow(labelStripH > 0 ? SW_SHOW : SW_HIDE);
	}
	if (m_editNamedMemo.GetSafeHwnd())
	{
		if (namedMemoH > 0)
		{
			MoveCtrl(IDC_NAMED_MEMO, rx, dy + gap / 2, rw, namedMemoH);   // 카드 아래 메모
			dy += namedMemoH + gap;
		}
		m_editNamedMemo.ShowWindow(namedMemoH > 0 ? SW_SHOW : SW_HIDE);
	}
	if (m_mode == MODE_STUDIO && m_drill.IsEmpty() && m_actorStrip.GetSafeHwnd())   // 제작사 목록 상세 (영상 화면은 아래 태그 밑 배우 카드)
	{
		if (namedActorH > 0)
			MoveCtrl(IDC_ACTOR_STRIP, rx, (std::max)(dy + gap / 2, bottom - namedActorH), rw, namedActorH);   // 맨 아래 출연 배우 카드
		m_actorStrip.ShowWindow(namedActorH > 0 ? SW_SHOW : SW_HIDE);
	}
	if (!showDetail)
	{
		if (m_detailPane.GetSafeHwnd() && m_detailPane.IsWindowVisible())
			m_detailPane.ShowWindow(SW_HIDE);   // 영상 상세가 없는 화면 (UpdateLeftPane 과 같게)
		FlushLayoutRedraw();   // 옮긴 컨트롤 영역만
		return;
	}

	// 영상 상세 부품: 품번 줄 ~ 태그 줄을 담음 - 먼저 자리(위 · 왼쪽)를 잡아 두고 안의 칸을 놓은 뒤 높이를 맞춤
	const int paneTop = dy;
	auto placePane = [this, rx, rw, paneTop](int h)
	{
		if (!m_detailPane.GetSafeHwnd())
			return;
		CRect cur;
		m_detailPane.GetWindowRect(&cur);
		ScreenToClient(&cur);
		const CRect want(rx, paneTop, rx + rw, paneTop + (std::max)(0, h));
		if (cur == want)
			return;
		m_layoutDirty.push_back(cur);
		m_layoutDirty.push_back(want);
		m_detailPane.SetWindowPos(nullptr, want.left, want.top, want.Width(), want.Height(), SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
	};
	placePane(bottom - paneTop);

	MoveCtrl(IDC_STATIC_CODE_LBL, rx, dy + lblOff, lblW, lblH);     // 품번 (제목 위)
	{
		// 품번 칸은 14자 폭 (품번 글꼴 기준 + 테두리 여백), 오른쪽에 시리즈 라벨명
		int codeW = DX(70);
		if (m_editCode.GetSafeHwnd())
		{
			CClientDC cdc(&m_editCode);
			CFont* old = cdc.SelectObject(m_editCode.GetFont());
			codeW = cdc.GetTextExtent(L"ABCDEFG-123456").cx + ::GetSystemMetrics(SM_CXEDGE) * 2 + DX(6);   // 14자
			cdc.SelectObject(old);
		}
		const int copyW = dRowH;   // [복사] 정사각형
		codeW = (std::min)(codeW, (std::max)(DX(30), rw - lblW - copyW - 2));
		MoveCtrl(IDC_EDIT_CODE, rx + lblW, dy, codeW, dRowH);
		MoveCtrl(IDC_BTN_COPYCODE, rx + lblW + codeW + 2, dy, copyW, dRowH);   // 품번 칸 바로 오른쪽
		const int serX = lblW + codeW + 2 + copyW + DX(6);
		MoveCtrl(IDC_STATIC_CODE_SERIES, rx + serX, dy, (std::max)(0, rw - serX), dRowH);
	}
	dy += dRowH + vGap;

	MoveCtrl(IDC_STATIC_TITLE_LBL, rx, dy + lblOff, lblW, lblH);
	MoveCtrl(IDC_EDIT_TITLE, rx + lblW, dy, rw - lblW, titleH);   // 여러 줄 (4줄)
	dy += titleH + vGap;

	MoveCtrl(IDC_STATIC_RATING_LBL, rx, dy + lblOff, lblW, lblH);
	MoveCtrl(IDC_COMBO_RATING, rx + lblW, dy + (dRowH - rowH) / 2, DX(80), rowH);
	// 별점 오른쪽 물방울 카운트: 폭 = 아이콘 + 숫자에 꼭 맞게 (예전 고정 폭 DX(40) 은 숫자 오른쪽이 비어 있었음, 자릿수가 바뀌면 다시 배치)
	const int dropW = m_dropCounter.GetSafeHwnd() ? m_dropCounter.NeededWidth(rowH) : DX(40);
	MoveCtrl(IDC_DROP_COUNTER, rx + lblW + DX(86), dy + (dRowH - rowH) / 2, dropW, rowH);
	{
		// 물방울 바로 오른쪽 ~ [저장] 왼쪽: 재생 기록
		const int px = rx + lblW + DX(86) + dropW + DX(10), pr = rx + rw - DX(54);
		MoveCtrl(IDC_STATIC_PLAYINFO, px, dy, (std::max)(0, pr - px), dRowH);
	}
	MoveCtrl(IDC_BTN_SAVE, rx + rw - DX(50), dy + (dRowH - btnH) / 2, DX(50), btnH);
	dy += dRowH + vGap;

	MoveCtrl(IDC_STATIC_RELEASE_LBL, rx, dy + lblOff, lblW, lblH);
	MoveCtrl(IDC_DATE_RELEASE, rx + lblW, dy, DX(86), dRowH);
	{
		// 발매일 오른쪽: 검열 콤보 (라벨 없이) - 폭 = 가장 긴 항목 글자 + 여백 + ▼ 버튼
		const int cx0 = rx + lblW + DX(92);
		int cw = DX(60);
		if (m_comboCensor.GetSafeHwnd() && m_comboCensor.GetCount() > 0)
		{
			CClientDC cdc(&m_comboCensor);
			CFont* old = cdc.SelectObject(m_comboCensor.GetFont());
			int maxW = 0;
			for (int i = 0; i < m_comboCensor.GetCount(); ++i)
			{
				CString t;
				m_comboCensor.GetLBText(i, t);
				maxW = (std::max)(maxW, static_cast<int>(cdc.GetTextExtent(t).cx));
			}
			cdc.SelectObject(old);
			cw = maxW + 8 + ::GetSystemMetrics(SM_CXVSCROLL) + ::GetSystemMetrics(SM_CXEDGE) * 2 + 4;   // 글자 좌우 여백(4+4) + ▼ + 테두리
		}
		MoveCtrl(IDC_COMBO_CENSOR, cx0, dy, (std::max)(DX(30), (std::min)(cw, rx + rw - cx0)), DY(120));
	}
	dy += dRowH + vGap;

	MoveCtrl(IDC_STATIC_ACTORS_LBL, rx, dy + chipLblOff, lblW, lblH);
	MoveCtrl(IDC_EDIT_ACTORS, rx + lblW, dy, rw - lblW - DX(40), rowH);   // 숨김 (값 보관용)
	MoveCtrl(IDC_ACTOR_CHIPS, rx + lblW, dy, rw - lblW, actorChipsH);
	dy += actorChipsH + vGap;


	// 제작사 / 레이블: 레이블이 있으면 [레이블] 줄만, 없으면 [제작사] 줄만 (같은 자리)
	m_labelRowShown = LabelRowShown();
	MoveCtrl(IDC_EDIT_STUDIO, rx + lblW, dy, rw - lblW - DX(40), rowH);   // 숨김 (값 보관용)
	if (m_studioCard.GetSafeHwnd())
	{
		// 제작사 / 레이블 카드 한 장 (제작사 탭 상세의 카드 모양) + 오른쪽 [변경...]
		//  - 값은 숨긴 제작사 · 레이블 칩이 보관 (레이블이 있으면 레이블 카드, 없으면 제작사 카드)
		SetDlgItemText(IDC_STATIC_STUDIO_LBL, L"제작사");   // 제작사 줄 · 레이블 줄을 따로
		MoveCtrl(IDC_STATIC_STUDIO_LBL, rx, dy + 1 + (m_studioCardH - lblH) / 2, lblW, lblH);   // 카드 세로 가운데
		// 한 줄 카드: 상세 칸 전체 폭 (이미지 + 이름 가로 배치)
		if (m_studioCardW != rw - lblW)
		{
			m_studioCardW = (std::max)(DX(40), rw - lblW);
			m_studioCard.SetCardSize(m_studioCardW, m_studioCardH, 0);
		}
		MoveCtrl(IDC_STUDIO_CARD, rx + lblW, dy + 1, m_studioCardW, m_studioCardH);   // 더블클릭 = 변경 (버튼 없음)
		dy += m_studioCardH + 2 + vGap;
		// 레이블 줄 (제작사 줄 아래, 같은 모양 카드)
		if (m_labelCard.GetSafeHwnd())
		{
			SetDlgItemText(IDC_STATIC_LABEL_LBL, L"레이블");
			MoveCtrl(IDC_STATIC_LABEL_LBL, rx, dy + 1 + (m_studioCardH - lblH) / 2, lblW, lblH);
			m_labelCard.SetCardSize(m_studioCardW, m_studioCardH, 0);
			MoveCtrl(IDC_LABEL_CARD, rx + lblW, dy + 1, m_studioCardW, m_studioCardH);
			dy += m_studioCardH + 2 + vGap;
		}
		const UINT showIds[] = { IDC_STATIC_STUDIO_LBL, IDC_STUDIO_CARD, IDC_STATIC_LABEL_LBL, IDC_LABEL_CARD };
		const UINT hideIds[] = { IDC_STUDIO_CHIPS, IDC_LABEL_CHIPS, IDC_BTN_PICKSTUDIO };
		for (UINT id : showIds) if (CWnd* w = GetDlgItem(id)) w->ShowWindow(SW_SHOW);
		for (UINT id : hideIds) if (CWnd* w = GetDlgItem(id)) w->ShowWindow(SW_HIDE);
		{ m_studioCard.Invalidate(FALSE); if (m_labelCard.GetSafeHwnd()) m_labelCard.Invalidate(FALSE); }
		if (m_labelCard.GetSafeHwnd())
			m_labelCard.Invalidate(FALSE);
	}
	else if (m_labelRowShown)
	{
		MoveCtrl(IDC_STATIC_LABEL_LBL, rx, dy + chipLblOff, lblW, lblH);   // 레이블 (제작사 하위)
		MoveCtrl(IDC_LABEL_CHIPS, rx + lblW, dy, rw - lblW, labelChipsH);
		dy += labelChipsH + vGap;
	}
	else
	{
		MoveCtrl(IDC_STATIC_STUDIO_LBL, rx, dy + chipLblOff, lblW, lblH);
		MoveCtrl(IDC_STUDIO_CHIPS, rx + lblW, dy, rw - lblW, studioChipsH);   // 배우 선택과 같은 칩 입력
		dy += studioChipsH + vGap;
	}

	(void)seriesChipsH;   // 시리즈(품번) 칩은 숨김 (값 보관)
	// 시리즈 이름: 제작사 / 레이블 카드 아래 한 줄 글자 칸 (품번 시리즈와 별개)
	MoveCtrl(IDC_STATIC_SERIES_LBL, rx, dy + lblOff, lblW, lblH);
	MoveCtrl(IDC_EDIT_SERIES, rx + lblW, dy, rw - lblW, dRowH);
	dy += dRowH + vGap;

	MoveCtrl(IDC_STATIC_TAGS_LBL, rx, dy + chipLblOff, lblW, lblH);
	MoveCtrl(IDC_EDIT_TAGS, rx + lblW, dy, rw - lblW - DX(40), rowH);   // 숨김 (값 보관용)
	MoveCtrl(IDC_TAG_CHIPS, rx + lblW, dy, rw - lblW, chipsH);
	dy += chipsH + vGap;
	placePane(dy - paneTop);   // 부품 높이 = 태그 줄까지 (아래 배우 카드 · 스크린샷 띠는 부품 밖)

	if (stripH > 0)
	{
		if (ShotStripShown() && m_shotStrip.GetSafeHwnd())
		{
			// 영상 스크린샷: 출연 배우 카드와 같은 높이 안에 가로 m_shotCols 칸 (16:9 칸, 설정 창), 넘치면 세로 스크롤
			//  (세로 스크롤바가 생겨도 그 수만큼 들어가도록 스크롤바 자리 = m_barH(7) + 3 을 빼고 나눔)
			const int gapS = DX(4);
			const int cols = (std::max)(1, m_shotCols);
			const int sw = (std::max)(DX(32), (rw - (m_shotStrip.BarHeight() + 3) - gapS * (cols - 1)) / cols);
			const int sh = sw * 9 / 16;
			if (sh != m_shotCardH || sw != m_shotCardW)
			{
				m_shotCardH = sh;
				m_shotCardW = sw;
				m_shotStrip.SetCardSize(sw, sh, gapS);
				m_shotThumbs.clear();   // 칸 크기가 바뀌면 다시 축소
			}
			MoveCtrl(IDC_SHOT_STRIP, rx, (std::max)(dy, bottom - stripH), rw, stripH);
		}
		else
			MoveCtrl(IDC_ACTOR_STRIP, rx, (std::max)(dy, bottom - stripH), rw, stripH);   // 태그 아래 출연 배우 카드 띠 (전체 폭)
	}

	// 내장 플레이어: 왼쪽 격자 영역 전체 (탭 아래 ~ 아래 버튼 줄 위), 그 안의 다른 컨트롤은 숨김
	if (m_playerOn && m_player.GetSafeHwnd() && !m_player.IsFullscreen())
	{
		MoveCtrl(IDC_PLAYER_VIEW, lx, top, leftW, bottom - top);
		ApplyPlayerPane();
	}
	// 홈: 탭 줄 아래 ~ 아래 버튼 줄 위 전체 (좌우 여백까지), 그 안의 다른 컨트롤은 숨김
	if (m_homeOn && m_homeView.GetSafeHwnd())
	{
		MoveCtrl(IDC_HOME_VIEW, m, top, cx - m * 2, bottom - top);
		ApplyHomePane();
	}

	FlushLayoutRedraw();   // 옮긴 컨트롤 영역만 다시 그림 (그대로인 버튼은 깜빡이지 않음)
}

void CRuliTissueDlg::ApplyDetailFonts()
{
	// 영상 상세보기의 글자 컨트롤(라벨 · 파일 이름 · 이미지 줄 · 품번 · 제목 · 발매일 · 배우 / 스튜디오 / 태그 칩)을 1pt 크게
	if (!m_detailFont.GetSafeHandle())
	{
		LOGFONT lf = {};
		GetFont()->GetLogFont(&lf);
		CClientDC sdc(this);
		const int dpi = (std::max)(1, sdc.GetDeviceCaps(LOGPIXELSY));
		const double pt = std::abs(lf.lfHeight) * 72.0 / dpi;
		lf.lfHeight = -static_cast<LONG>(std::lround((pt + 1.0) * dpi / 72.0));
		m_detailFont.CreateFontIndirect(&lf);
		CFont* old = sdc.SelectObject(&m_detailFont);
		TEXTMETRIC tm = {};
		sdc.GetTextMetrics(&tm);
		sdc.SelectObject(old);
		m_detailTmH = tm.tmHeight;
	}
	const UINT ids[] = {
		IDC_STATIC_NAME_LBL, IDC_STATIC_NAME, IDC_STATIC_IMAGE,
		IDC_STATIC_CODE_LBL, IDC_EDIT_CODE, IDC_STATIC_CODE_SERIES, IDC_STATIC_TITLE_LBL, IDC_EDIT_TITLE,
		IDC_STATIC_RATING_LBL, IDC_STATIC_RELEASE_LBL, IDC_DATE_RELEASE,
		IDC_STATIC_ACTORS_LBL, IDC_STATIC_STUDIO_LBL, IDC_STATIC_LABEL_LBL, IDC_STATIC_SERIES_LBL, IDC_EDIT_SERIES, IDC_STATIC_TAGS_LBL };
	for (UINT id : ids)
		if (CWnd* w = GetDlgItem(id))
			w->SetFont(&m_detailFont, FALSE);
	CTagChipCtrl* chips[] = { &m_actorChips, &m_studioChips, &m_labelChips, &m_seriesChips, &m_tagChips };
	for (CTagChipCtrl* c : chips)
		if (c->GetSafeHwnd())
			c->SetFont(&m_detailFont, FALSE);
}

void CRuliTissueDlg::OnMove(int x, int y)
{
	CDialogEx::OnMove(x, y);
	if (m_layoutReady)
		HideSuggestions();   // 창을 옮기면 후보 목록이 따로 떠 있지 않도록 닫음
	if (m_homeOn && m_homeView.GetSafeHwnd())
		m_homeView.OwnerMoved();   // 홈 배너 겹쳐 표시 글자 · 뮤트 버튼이 바로 따라오게
}

void CRuliTissueDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialogEx::OnSize(nType, cx, cy);
	if (m_layoutReady)
		HideSuggestions();
	if (nType != SIZE_MINIMIZED)
		LayoutControls(cx, cy);
}

void CRuliTissueDlg::OnGetMinMaxInfo(MINMAXINFO* lpMMI)
{
	UINT dpi = 96;
	if (GetSafeHwnd())
	{
		const UINT d = ::GetDpiForWindow(m_hWnd);
		if (d) dpi = d;
	}
	lpMMI->ptMinTrackSize.x = MulDiv(900, dpi, 96);
	lpMMI->ptMinTrackSize.y = MulDiv(720, dpi, 96);
	CDialogEx::OnGetMinMaxInfo(lpMMI);
}

void CRuliTissueDlg::UpdateLeftPane()
{
	const bool actorGrid = IsActorGridMode();
	const bool catList = IsCategoryListMode();
	const bool drill = (m_mode != MODE_VIDEO && !m_drill.IsEmpty());
	const bool showVideos = !actorGrid && !catList;

	m_listCat.ShowWindow(catList && (!CatGridActive() || StudioListView()) ? SW_SHOW : SW_HIDE);   // 제작사 [리스트]: 격자는 도구줄만, 그 아래 목록 컨트롤
	m_catGrid.SetShowImage(m_mode != MODE_TAG);   // 태그 카드는 이미지 없이 글자만
	if (m_mode == MODE_STUDIO || TagLikeMode())
		m_catGrid.SetFixedTile(m_scardW, m_scardH);   // 스튜디오: 로고 카드, 태그: 꼬리표 카드, 컬렉션: 대표 영상 카드
	else
		m_catGrid.SetFixedTile(0, 0);
	m_catGrid.ShowWindow(catList && CatGridActive() ? SW_SHOW : SW_HIDE);
	if (m_catPane.GetSafeHwnd())
		m_catPane.ShowWindow(catList ? SW_SHOW : SW_HIDE);   // 카드 목록 부품 (안의 격자 · 목록은 위에서 하나씩)
	m_actorGrid.ShowWindow(actorGrid ? SW_SHOW : SW_HIDE);
	if (m_actorPane.GetSafeHwnd())
		m_actorPane.ShowWindow(actorGrid ? SW_SHOW : SW_HIDE);   // 배우 목록 부품
	GetDlgItem(IDC_BTN_ACTOR_BACK)->ShowWindow(drill ? SW_SHOW : SW_HIDE);
	// 배우 출연작 화면: [◀ 배우 목록] 줄 아래 배우 사진 + 정보 (고정) - 이름은 정보 쪽에 크게 나오므로 제목 글자는 숨김
	const bool drillHeader = DrillHeaderShown();
	const bool colHeader = NamedHeaderShown();   // 컬렉션 · 제작사 영상 화면: 커버 · 로고 + 제목 · 메모 (제목 글자는 숨김)
	GetDlgItem(IDC_STATIC_ACTOR_TITLE)->ShowWindow(drill && !drillHeader && !colHeader ? SW_SHOW : SW_HIDE);
	if (m_colCover.GetSafeHwnd()) m_colCover.ShowWindow(colHeader ? SW_SHOW : SW_HIDE);
	if (m_colInfo.GetSafeHwnd()) m_colInfo.ShowWindow(colHeader ? SW_SHOW : SW_HIDE);
	if (m_drillPhoto.GetSafeHwnd()) m_drillPhoto.ShowWindow(drillHeader ? SW_SHOW : SW_HIDE);
	if (m_drillPanel.GetSafeHwnd()) m_drillPanel.ShowWindow(drillHeader ? SW_SHOW : SW_HIDE);
	// 영상은 격자만 표시 (목록 컨트롤은 숨겨 둔 채 선택/데이터 관리용으로만 사용)
	// 영상 탭 [리스트] 보기: 목록 컨트롤을 보이고, 격자는 머리 영역(도구줄)만 (스크롤바 없음)
	const bool videoList = VideoListActive();
	m_list.ShowWindow(videoList ? SW_SHOW : SW_HIDE);
	m_grid.SetScrollHidden(videoList);
	m_catGrid.SetScrollHidden(StudioTreeActive() || StudioListView());   // 제작사 [계층]: 트리가 자기 스크롤바를 씀 → 격자(도구줄 머리 영역)의 세로 스크롤바는 숨김 (두 개 겹쳐 보이던 문제)
	if (m_zoomSlider.GetSafeHwnd())
		m_zoomSlider.ShowWindow(videoList || ActorTreemapActive() || StudioListView() ? SW_HIDE : SW_SHOW);   // [리스트] 보기 · 배우 [트리맵] 은 카드가 없으므로 확대 슬라이더 숨김
	m_grid.ShowWindow(showVideos && !YearViewActive() ? SW_SHOW : SW_HIDE);   // 연도별 보기에서는 격자(도구줄 포함) 숨김
	if (m_videoPane.GetSafeHwnd())
		m_videoPane.ShowWindow(showVideos ? SW_SHOW : SW_HIDE);   // 영상 목록 부품 (안의 격자 · 목록 · 연도별은 하나씩)
	if (m_yearView.GetSafeHwnd())
		m_yearView.ShowWindow(showVideos && YearViewActive() ? SW_SHOW : SW_HIDE);   // 배우 출연작 [연도별]
	for (CDarkButton& b : m_drillViewBtns)
		if (b.GetSafeHwnd())
			b.ShowWindow(drillHeader ? SW_SHOW : SW_HIDE);   // [격자] [연도별] 은 배우 출연작 화면에서만
	for (CDarkButton& b : m_studioViewBtns)
		if (b.GetSafeHwnd())
			b.ShowWindow(catList && m_mode == MODE_STUDIO ? SW_SHOW : SW_HIDE);   // [격자] [리스트] 는 제작사 카드 목록에서만
	for (CDarkButton& b : m_genderBtns)
		if (b.GetSafeHwnd())
			b.ShowWindow(actorGrid ? SW_SHOW : SW_HIDE);   // [선택없음] [여성만] [남성만] 은 배우 격자에서만
	for (int i = 0; i < 2; ++i)
		if (m_actorViewBtns[i].GetSafeHwnd())
		{
			m_actorViewBtns[i].SetChecked(i == m_actorView);
			m_actorViewBtns[i].ShowWindow(actorGrid ? SW_SHOW : SW_HIDE);   // [격자] [트리맵] 은 배우 목록에서만
		}
	if (m_comboTmBasis.GetSafeHwnd())
		m_comboTmBasis.ShowWindow(ActorTreemapActive() ? SW_SHOW : SW_HIDE);   // 기준 콤보는 트리맵 보기에서만
	if (m_treemap.GetSafeHwnd())
		m_treemap.ShowWindow(ActorTreemapActive() ? SW_SHOW : SW_HIDE);
	if (m_studioTree.GetSafeHwnd() && !StudioTreeActive())
		m_studioTree.ShowWindow(SW_HIDE);   // 보일 때는 LayoutStudioTree 가 자리를 잡고 보임
	{
		// [격자] [리스트] [패키지]: 영상 탭 · 배우 출연작(연도별 제외) · 제작사(레이블) · 태그 · 컬렉션 영상 화면, 선택은 그 화면 값
		const int vs = VideoViewSlot();
		for (int i = 0; i < 5; ++i)
			if (m_videoModeBtns[i].GetSafeHwnd())
			{
				if (vs >= 0)
					m_videoModeBtns[i].SetChecked(i == m_videoView[vs]);
				const bool show = vs >= 0 && (i < 4 || vs == 2);   // [레이블] 은 제작사 · 레이블 영상 화면만
				m_videoModeBtns[i].ShowWindow(show ? SW_SHOW : SW_HIDE);
			}
		if (m_videoModeBtns[3].GetSafeHwnd())
			m_videoModeBtns[3].SetSegment(vs == 2 ? CDarkButton::SEG_MIDDLE : CDarkButton::SEG_RIGHT);   // [월 모드] 오른쪽에 [레이블] 이 붙으면 가운데
		// 예전 [가로|세로] 는 [패키지] 로 옮겨서 쓰지 않음
		for (CDarkButton& b : m_videoViewBtns)
			if (b.GetSafeHwnd())
				b.ShowWindow(SW_HIDE);
	}
	{
		// [장르숨김] [전체]: 영상 탭 · 배우 출연작 · 제작사(레이블) 영상 화면 (연도별 보기 제외), 선택은 그 화면 값
		const int gs = GenreSlot();
		const bool genreBtns = gs >= 0 && !YearViewActive() && !VideoLabelActive();   // [레이블] 보기: 장르 숨김
		for (int i = 0; i < 2; ++i)
			if (m_genreBtns[i].GetSafeHwnd())
			{
				if (gs >= 0)
					m_genreBtns[i].SetChecked((i == 1) == m_genreShow[gs]);
				m_genreBtns[i].ShowWindow(genreBtns ? SW_SHOW : SW_HIDE);
			}
	}
	if (m_genreBar.GetSafeHwnd())
		m_genreBar.ShowWindow(GenreBarActive() ? SW_SHOW : SW_HIDE);

	// [표시: 목록 | 격자]는 스튜디오/태그 목록에서만, [정렬]은 영상이 보일 때만
	const UINT viewIds[] = { IDC_STATIC_VIEW, IDC_RADIO_LISTVIEW, IDC_RADIO_GRIDVIEW };
	for (UINT id : viewIds)
		GetDlgItem(id)->ShowWindow(SW_HIDE);   // 모든 화면이 격자 표시라 [표시: 목록 | 격자]는 사용하지 않음
	const UINT sortIds[] = { IDC_COMBO_SORT, IDC_BTN_SORTDIR };
	for (UINT id : sortIds)
		GetDlgItem(id)->ShowWindow((showVideos && !VideoLabelActive()) || (actorGrid && !ActorTreemapActive()) || IsCatCardMode() ? SW_SHOW : SW_HIDE);   // [레이블] 보기: 정렬 숨김 (레이블 순번으로 고정)   // 배우 [트리맵]: 정렬 숨김 (값 큰 순서)   // 배우 격자: [이름 | 작품수], 제작사 · 태그 카드: [이름 | 영상수]
	// 목록 위 도구줄: [검색] [별점(영상이 보일 때만)] ... - 예전 "검색" / "별점" / "정렬" 글자는 쓰지 않음
	const UINT oldLabels[] = { IDC_STATIC_SEARCH, IDC_STATIC_FILTER, IDC_STATIC_SORT };
	for (UINT id : oldLabels)
		if (CWnd* w = GetDlgItem(id)) w->ShowWindow(SW_HIDE);
	GetDlgItem(IDC_COMBO_FILTER)->ShowWindow(SW_HIDE);   // 별점 거르기 콤보는 없앰 (어느 화면에서도 숨김, 거르기도 하지 않음)
	GetDlgItem(IDC_COMBO_PAGESIZE)->ShowWindow(StudioListView() || StudioTreeActive() || ActorTreemapActive() || VideoLabelActive() ? SW_HIDE : SW_SHOW);   // [레이블]: 페이지 없이 전체   // 배우 [트리맵]: 페이지 없이 전체   // 제작사 [리스트]: 페이지당 개수 숨김 (전체 표시)
	UpdateSortUI();   // 영상 / 배우 정렬 항목으로 콤보 채움
	UpdatePager();

	// 영상 상세 정보(편집 칸)는 영상 탭 + 배우 출연작 화면에서 표시 (태그 아래 배우 카드는 영상 탭에서만)
	const bool showDetail = ShowVideoDetail();
	if (!showDetail)
		HideSuggestions();
	const UINT detailIds[] = {
		IDC_STATIC_NAME_LBL,
		IDC_STATIC_CODE_LBL, IDC_EDIT_CODE, IDC_BTN_COPYCODE, IDC_STATIC_TITLE_LBL, IDC_EDIT_TITLE, IDC_BTN_CHANGEIMAGE, IDC_BTN_SEARCHIMAGE, IDC_MEDIA_INFO,   // 품번 오른쪽 레이블 글자(IDC_STATIC_CODE_SERIES)는 늘 숨김 - 아래 레이블 카드로
		IDC_STATIC_RATING_LBL, IDC_COMBO_RATING, IDC_DROP_COUNTER, IDC_STATIC_PLAYINFO, IDC_BTN_SAVE,
		IDC_STATIC_RELEASE_LBL, IDC_DATE_RELEASE, IDC_COMBO_CENSOR,
		IDC_STATIC_ACTORS_LBL, IDC_ACTOR_CHIPS,
		IDC_STATIC_STUDIO_LBL, IDC_STUDIO_CHIPS,
		IDC_STATIC_LABEL_LBL, IDC_LABEL_CHIPS, IDC_STUDIO_CARD, IDC_LABEL_CARD,
		IDC_STATIC_TAGS_LBL, IDC_TAG_CHIPS
	};
	for (UINT id : detailIds)
	{
		if (CWnd* w = GetDlgItem(id))
		{
			// 부품(영상 상세) 안의 칸은 늘 보이게 두고 부품을 보이고 / 숨김, 부품 밖 칸(파일 이름 줄 · 이미지 버튼 등)은 하나씩
			const bool inPane = m_detailPane.GetSafeHwnd() && ::GetParent(w->GetSafeHwnd()) == m_detailPane.GetSafeHwnd();
			w->ShowWindow(inPane || showDetail ? SW_SHOW : SW_HIDE);
		}
	}
	if (m_detailPane.GetSafeHwnd())
		m_detailPane.ShowWindow(showDetail ? SW_SHOW : SW_HIDE);
	if (CWnd* w = GetDlgItem(IDC_STATIC_CODE_SERIES))
		w->ShowWindow(SW_HIDE);   // 품번 오른쪽 레이블 · 설명 글자 없앰
	// 시리즈(품번) 칩은 숨김 (값 보관), 시리즈 이름 글자 칸을 표시
	if (CWnd* w = GetDlgItem(IDC_SERIES_CHIPS))
		w->ShowWindow(SW_HIDE);
	for (UINT id : { static_cast<UINT>(IDC_STATIC_SERIES_LBL), static_cast<UINT>(IDC_EDIT_SERIES) })
		if (CWnd* w = GetDlgItem(id))
			w->ShowWindow(showDetail ? SW_SHOW : SW_HIDE);
	if (m_actorStrip.GetSafeHwnd())
		m_actorStrip.ShowWindow(VideoStripShown() && !ShotStripShown() ? SW_SHOW : SW_HIDE);
	if (m_shotStrip.GetSafeHwnd())
		m_shotStrip.ShowWindow(ShotStripShown() ? SW_SHOW : SW_HIDE);   // 설정: 출연 배우 카드 대신 영상 스크린샷
	// 배우 별점은 배우 격자 화면에서만
	// 배우 격자 화면: 이름/정보 두 줄 대신 배우 상세 패널
	// 태그 탭: 오른쪽 상세 페이지(이미지 + 이름/정보) 자체를 숨김
	const bool noDetailPane = TagLikeMode();   // 태그 · 컬렉션
	if (m_actorPanel.GetSafeHwnd())
		m_actorPanel.ShowWindow(actorGrid ? SW_SHOW : SW_HIDE);
	m_staticName.ShowWindow(actorGrid || noDetailPane ? SW_HIDE : SW_SHOW);
	m_staticImage.ShowWindow(actorGrid || noDetailPane ? SW_HIDE : SW_SHOW);
	m_preview.ShowWindow(noDetailPane ? SW_HIDE : SW_SHOW);
	// 제작사 탭 상세 전용 (메모 · 레이블 카드 · 출연 배우 카드): 다른 탭에서는 숨김 (제작사 탭은 LayoutControls 가 다시 정함)
	if (m_mode != MODE_STUDIO)
	{
		if (m_editNamedMemo.GetSafeHwnd()) m_editNamedMemo.ShowWindow(SW_HIDE);
		if (m_labelStrip.GetSafeHwnd() && !actorGrid) m_labelStrip.ShowWindow(SW_HIDE);   // 배우 상세는 LayoutControls 가 정함
		if (m_namedLinks.GetSafeHwnd()) m_namedLinks.ShowWindow(SW_HIDE);
		if (m_mode != MODE_VIDEO && m_actorStrip.GetSafeHwnd()) m_actorStrip.ShowWindow(SW_HIDE);
	}

	if (m_layoutReady)
	{
		CRect client;
		GetClientRect(&client);
		LayoutControls(client.Width(), client.Height());
	}
}

void CRuliTissueDlg::RelayoutDropCounter()
{
	// 물방울 카운트 폭은 숫자에 맞춤 → 자릿수가 바뀌어 폭이 달라졌을 때만 다시 배치
	if (!m_layoutReady || !m_dropCounter.GetSafeHwnd())
		return;
	CRect wr;
	m_dropCounter.GetWindowRect(&wr);
	if (m_dropCounter.NeededWidth(wr.Height()) == wr.Width())
		return;
	CRect client;
	GetClientRect(&client);
	LayoutControls(client.Width(), client.Height());
}

void CRuliTissueDlg::ApplyColors()
{
	DarkTitle::Apply(GetSafeHwnd());   // 제목 표시줄을 프로그램 색으로 (어두운 모드 · Windows 11 은 제목 표시줄 색까지)
	if (!m_bgBrush.GetSafeHandle())
		m_bgBrush.CreateSolidBrush(kBackColor);
	if (!m_editBrush.GetSafeHandle())
		m_editBrush.CreateSolidBrush(kEditColor);

	// 목록 컨트롤
	CListCtrl* lists[] = { &m_list, &m_listCat };
	for (CListCtrl* l : lists)
	{
		l->SetBkColor(kBackColor);
		l->SetTextBkColor(kBackColor);
		l->SetTextColor(kTextColor);
	}

	// 콤보박스 (#394B59) / 날짜 컨트롤 (#1B252C)
	{
		CClientDC dc(this);
		CFont* old = dc.SelectObject(GetFont());
		TEXTMETRIC tm = {};
		dc.GetTextMetrics(&tm);
		dc.SelectObject(old);
		const int itemH = tm.tmHeight + 6;
		const int fieldH = (std::max)(itemH - 2, DY(13) - 6);   // 에디트와 비슷한 높이
		CDarkCombo* combos[] = { &m_comboFilter, &m_comboSort, &m_comboPageSize, &m_comboTmBasis };
		for (CDarkCombo* c : combos)
		{
			c->SetColors(kComboColor, kTextColor, TCOL(TC_SEL));
			c->SetHeights(fieldH, itemH);
		}
	}
	m_dateRelease.SetColors(kDateColor, kTextColor, TCOL(TC_EDGE));

	// 버튼 (#137CBD)
	const UINT buttons[] = {
		IDC_BTN_ADDFOLDER, IDC_BTN_REMOVEFOLDER, IDC_BTN_REFRESH, IDC_BTN_RESCAN, IDC_BTN_ACTORS, IDC_BTN_TOOLS,
		IDC_BTN_ACTOR_BACK, IDC_BTN_SAVE, IDC_BTN_PICKACTORS, IDC_BTN_PICKVALIASES, IDC_BTN_PICKSTUDIO, IDC_BTN_PICKTAGS,
		IDC_BTN_OPENDEFAULT, IDC_BTN_DELETE, IDC_BTN_EXPLORER, IDC_BTN_SORTDIR, IDC_BTN_OPENDB, IDC_BTN_CHANGEIMAGE, IDC_BTN_SEARCHIMAGE,
		IDC_BTN_APPLYDB, IDC_BTN_EXPORTTXT
	};
	for (size_t i = 0; i < _countof(buttons) && i < _countof(m_darkButtons); ++i)
	{
		if (m_darkButtons[i].GetSafeHwnd() || m_darkButtons[i].Attach(buttons[i], this))
		{
			// 삭제/제거 버튼은 빨간색
			const bool danger = (buttons[i] == IDC_BTN_DELETE || buttons[i] == IDC_BTN_REMOVEFOLDER);
			const bool isSave = (buttons[i] == IDC_BTN_SAVE || buttons[i] == IDC_BTN_APPLYDB);   // 저장 · DB 반영 버튼은 초록색
			m_darkButtons[i].SetColors(danger ? kDangerColor : (isSave ? kSaveColor : kButtonColor), RGB(255, 255, 255), kBackColor);
		}
	}

	// 정렬 방향 버튼: 정렬 콤보와 붙은 한 묶음 (콤보 색 · 오른쪽 칸 모양, 아이콘만)
	for (CDarkButton& b : m_darkButtons)
		if (b.GetSafeHwnd() && b.GetDlgCtrlID() == IDC_BTN_SORTDIR)
		{
			b.SetColors(kComboColor, RGB(255, 255, 255), kBackColor);
			b.SetSegment(CDarkButton::SEG_RIGHT);
		}

	// 제작사 탭 [격자] [리스트] · 영상 탭 [장르숨김] [전체] 토글 (테마 색 다시)
	for (CDarkButton& b : m_studioViewBtns)
		if (b.GetSafeHwnd())
		{
			b.SetColors(kButtonColor, RGB(255, 255, 255), kBackColor);
			b.SetToggle(kComboColor, TCOL(TC_TOGGLETEXT));
		}
	for (CDarkButton& b : m_genreBtns)
		if (b.GetSafeHwnd())
		{
			b.SetColors(kButtonColor, RGB(255, 255, 255), kBackColor);
			b.SetToggle(kComboColor, TCOL(TC_TOGGLETEXT));
		}
	for (CDarkButton& b : m_videoViewBtns)
		if (b.GetSafeHwnd())
		{
			b.SetColors(kButtonColor, RGB(255, 255, 255), kBackColor);
			b.SetToggle(kComboColor, TCOL(TC_TOGGLETEXT));
		}
	for (CDarkButton& b : m_genderBtns)
		if (b.GetSafeHwnd())
		{
			b.SetColors(kButtonColor, RGB(255, 255, 255), kBackColor);
			b.SetToggle(kComboColor, TCOL(TC_TOGGLETEXT));
		}
	for (CDarkButton& b : m_videoModeBtns)
		if (b.GetSafeHwnd())
		{
			b.SetColors(kButtonColor, RGB(255, 255, 255), kBackColor);
			b.SetToggle(kComboColor, TCOL(TC_TOGGLETEXT));
		}
	if (m_list.GetSafeHwnd())
		CDarkDialogTheme::ThemeChild(m_list.GetSafeHwnd());
	if (m_genreBar.GetSafeHwnd())
		m_genreBar.Invalidate(FALSE);
	if (m_btnCopyCode.GetSafeHwnd())
		m_btnCopyCode.SetColors(TCOL(TC_COMBO), RGB(255, 255, 255), kBackColor);   // 품번 [복사]

	// 설정 버튼 (회색 바탕 + 흰 톱니바퀴)
	if (m_btnSettings.GetSafeHwnd() || m_btnSettings.Attach(IDC_BTN_SETTINGS, this))
	{
		m_btnSettings.SetColors(TCOL(TC_COMBO), RGB(255, 255, 255), kBackColor);
		m_btnSettings.SetIcon(CDarkButton::ICON_GEAR);
	}

	// 격자 / 미리보기
	m_grid.SetBackColor(kBackColor);
	m_actorGrid.SetBackColor(kBackColor);
	m_catGrid.SetBackColor(kBackColor);
	m_preview.SetBackColor(TCOL(TC_PREVIEW));

	// 영상 / 배우 / 스튜디오 / 태그 / 컬렉션: 토글 버튼 (선택 #137CBD, 나머지 #394B59)
	for (int i = 0; i < MODE_COUNT; ++i)
	{
		if (m_modeButtons[i].GetSafeHwnd() || m_modeButtons[i].Attach(IDC_RADIO_VIDEO + i, this))
		{
			m_modeButtons[i].SetColors(kButtonColor, RGB(255, 255, 255), kBackColor);
			m_modeButtons[i].SetToggle(kComboColor, TCOL(TC_TOGGLETEXT));
			if (i == MODE_VIDEO)
				m_modeButtons[i].SetIcon(CDarkButton::ICON_PLAY);     // [● ▶ 영상]
			else if (i == MODE_ACTOR)
				m_modeButtons[i].SetIcon(CDarkButton::ICON_PERSON);   // [사람 배우]
			else if (i == MODE_STUDIO)
				m_modeButtons[i].SetIcon(CDarkButton::ICON_CAMERA);   // [카메라 스튜디오]
			else if (i == MODE_TAG)
				m_modeButtons[i].SetIcon(CDarkButton::ICON_TAG);      // [꼬리표 태그]
			else if (i == MODE_COLLECTION)
				m_modeButtons[i].SetIcon(CDarkButton::ICON_COLLECTION);   // [겹친 화면 컬렉션]
		}
	}
	if (m_homeButton.GetSafeHwnd() || m_homeButton.Attach(IDC_BTN_HOME, this))
	{
		m_homeButton.SetColors(kButtonColor, RGB(255, 255, 255), kBackColor);
		m_homeButton.SetToggle(kComboColor, TCOL(TC_TOGGLETEXT));
		m_homeButton.SetIcon(CDarkButton::ICON_HOME);   // [집 홈]
	}
	UpdateModeButtons();

	// 페이지 버튼: 지금 페이지는 파란색, 나머지는 회색 (토글)
	for (int i = 0; i < _countof(m_pageButtons); ++i)
	{
		if (m_pageButtons[i].GetSafeHwnd() || m_pageButtons[i].Attach(IDC_PAGE_FIRST + i, this))
		{
			m_pageButtons[i].SetColors(kButtonColor, RGB(255, 255, 255), kBackColor);
			m_pageButtons[i].SetToggle(kComboColor, RGB(220, 226, 232));
		}
	}

	// 라디오 버튼은 테마가 켜져 있으면 글자색을 바꿀 수 없으므로 테마를 끔
	const UINT radios[] = { IDC_RADIO_LISTVIEW, IDC_RADIO_GRIDVIEW };
	for (UINT id : radios)
	{
		if (CWnd* w = GetDlgItem(id))
			::SetWindowTheme(w->GetSafeHwnd(), L"", L"");
	}
	Invalidate();
}

void CRuliTissueDlg::CreateScrollBars()
{
	// 목록 / 분류 목록 / 메모 / 격자의 스크롤바를 #6C7478 로 직접 그림
	struct Target { CWnd* wnd; bool vertical; CDarkScrollBar::TargetType type; };
	const Target targets[] = {
		{ &m_list,      true,  CDarkScrollBar::TARGET_LISTVIEW },
		{ &m_list,      false, CDarkScrollBar::TARGET_LISTVIEW },
		{ &m_listCat,   true,  CDarkScrollBar::TARGET_LISTVIEW },
		{ &m_listCat,   false, CDarkScrollBar::TARGET_LISTVIEW },
		{ &m_editMemo,  true,  CDarkScrollBar::TARGET_EDIT },
		{ &m_grid,      true,  CDarkScrollBar::TARGET_GRID },
		{ &m_actorGrid, true,  CDarkScrollBar::TARGET_GRID },
		{ &m_catGrid,   true,  CDarkScrollBar::TARGET_GRID },
		{ &m_catGrid,   false, CDarkScrollBar::TARGET_GRID },   // 제작사 탭 [리스트] 좌우 스크롤
		{ &m_yearView,  true,  CDarkScrollBar::TARGET_GRID },   // 배우 출연작 [연도별] (세로 · 가로)
		{ &m_yearView,  false, CDarkScrollBar::TARGET_GRID },
		{ &m_studioTree, true,  CDarkScrollBar::TARGET_GRID },  // 제작사 [계층] (세로 · 가로)
		{ &m_studioTree, false, CDarkScrollBar::TARGET_GRID },
		{ &m_homeView,  true,  CDarkScrollBar::TARGET_GRID },   // 홈 (세로) - m_scrollBars[13] (ApplyHomePane 에서 숨기지 않음)
	};
	for (size_t i = 0; i < _countof(targets) && i < _countof(m_scrollBars); ++i)
	{
		if (m_scrollBars[i].GetSafeHwnd() || !targets[i].wnd->GetSafeHwnd())
			continue;
		m_scrollBars[i].SetColors(kScrollColor, TCOL(TC_SCROLLTHUMB), TCOL(TC_SCROLLTHUMBHOT));
		if (targets[i].wnd != &m_homeView)
			m_scrollBars[i].m_suppress = [this]() { return m_homeOn; };   // 홈 화면이면 다른 탭 목록의 스크롤바는 숨김 (홈 위로 떠 보이지 않게)
		m_scrollBars[i].Create(this, targets[i].wnd, targets[i].vertical, targets[i].type);
		// 격자 목록(영상 · 배우 · 제작사 / 태그 / 컬렉션 · 연도별 · [계층])의 세로 스크롤바는 고정식 - 늘 펼친 모양
		//  (마우스를 올려야 굵어지는 자동 숨김은 어디를 잡아야 할지 몰라 불편했음, 홈 · 리스트 · 메모는 그대로)
		if (targets[i].vertical && targets[i].type == CDarkScrollBar::TARGET_GRID && targets[i].wnd != &m_homeView)
			m_scrollBars[i].SetAlwaysExpanded(true);
	}
}

void CRuliTissueDlg::UpdateModeButtons()
{
	for (int i = 0; i < MODE_COUNT; ++i)
	{
		if (m_modeButtons[i].GetSafeHwnd())
			m_modeButtons[i].SetChecked(!m_homeOn && i == m_mode);   // 홈이 켜져 있으면 [홈]만 고른 상태
	}
	if (m_homeButton.GetSafeHwnd())
		m_homeButton.SetChecked(m_homeOn);
}

HBRUSH CRuliTissueDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	if (!m_bgBrush.GetSafeHandle())
		return CDialogEx::OnCtlColor(pDC, pWnd, nCtlColor);

	switch (nCtlColor)
	{
	case CTLCOLOR_DLG:
		return m_bgBrush;

	case CTLCOLOR_EDIT:
		// 에디트 (검색, 제목, 메모 등)
		pDC->SetTextColor(kTextColor);
		pDC->SetBkColor(kEditColor);
		return m_editBrush;

	case CTLCOLOR_STATIC:
	{
		// 읽기 전용/비활성 에디트도 CTLCOLOR_STATIC 을 보냄 → 에디트 배경색 사용
		TCHAR cls[16] = {};
		::GetClassName(pWnd->GetSafeHwnd(), cls, 16);
		if (_tcsicmp(cls, _T("Edit")) == 0)
		{
			pDC->SetTextColor(pWnd->IsWindowEnabled() ? kTextColor : kDisabledText);
			pDC->SetBkColor(kEditColor);
			return m_editBrush;
		}
		pDC->SetTextColor(kTextColor);
		pDC->SetBkColor(kBackColor);
		pDC->SetBkMode(TRANSPARENT);
		return m_bgBrush;
	}

	case CTLCOLOR_BTN:
		pDC->SetBkColor(kBackColor);
		return m_bgBrush;   // 버튼 모서리가 흰색으로 보이지 않도록
	}
	return CDialogEx::OnCtlColor(pDC, pWnd, nCtlColor);
}

void CRuliTissueDlg::SaveWindowPlacement()
{
	WINDOWPLACEMENT wp = { sizeof(wp) };
	if (GetWindowPlacement(&wp))
		AfxGetApp()->WriteProfileBinary(L"Settings", L"WindowPlacement", reinterpret_cast<LPBYTE>(&wp), sizeof(wp));
}

void CRuliTissueDlg::RestoreWindowPlacement()
{
	LPBYTE data = nullptr;
	UINT size = 0;
	if (!AfxGetApp()->GetProfileBinary(L"Settings", L"WindowPlacement", &data, &size) || !data)
		return;
	WINDOWPLACEMENT wp = {};
	const bool ok = (size == sizeof(wp));
	if (ok)
		memcpy(&wp, data, sizeof(wp));
	delete[] data;
	if (!ok || wp.length != sizeof(wp))
		return;

	// 저장된 위치가 지금 연결된 모니터 밖이면(모니터 구성 변경 등) 복원하지 않음
	CRect rc(wp.rcNormalPosition);
	if (rc.Width() < 200 || rc.Height() < 150 || !::MonitorFromRect(&rc, MONITOR_DEFAULTTONULL))
		return;
	if (wp.showCmd == SW_SHOWMINIMIZED || wp.showCmd == SW_MINIMIZE)
		wp.showCmd = SW_SHOWNORMAL;   // 최소화 상태로는 시작하지 않음
	wp.flags = 0;
	SetWindowPlacement(&wp);
}

void CRuliTissueDlg::RelayoutToolbarHeader()
{
	// 목록 도구줄(+ 장르 칩 줄)만 다시 배치하고 격자 머리 높이를 맞춤 (칩 줄 높이 · 페이지 버튼이 바뀐 뒤)
	if (!m_layoutReady || !m_toolbarHost || !m_toolbarHost->GetSafeHwnd())
		return;
	CRect hc;
	m_toolbarHost->GetClientRect(&hc);
	const int gap = DX(4);
	const int tbH = LayoutListToolbar(0, gap, hc.Width());
	m_toolbarHost->SetHeaderHeight(tbH + gap);
	if (m_toolbarHost == &m_actorGrid)
		LayoutTreemap();
	if (m_toolbarHost == &m_catGrid)
		LayoutStudioTree();
}
