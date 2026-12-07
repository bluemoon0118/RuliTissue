#include "pch.h"
#include "HomeView.h"
#include "TextDraw.h"
#include "DarkControls.h"   // WM_DARKSCROLL_SETPOS (직접 그린 스크롤바)
#include "VectorIcons.h"
#include <cmath>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
	// 배너 배우: 한 명에 한 줄 ('\n' 으로 나뉜 것)
	std::vector<CString> HeroActorLines(const CString& actors)
	{
		std::vector<CString> out;
		int pos = 0;
		while (!actors.IsEmpty())
		{
			CString s = actors.Tokenize(L"\n", pos);
			if (pos < 0)
				break;
			s.Trim();
			if (!s.IsEmpty() && static_cast<int>(out.size()) < CHomeView::kHeroActorLines)
				out.push_back(s);
		}
		return out;
	}

	const COLORREF kStarColor = RGB(0xF2, 0xC1, 0x4E);   // 별점 (노랑)
	const COLORREF kProgress = RGB(0xE5, 0x48, 0x4D);    // 이어 보기 진행 막대 (빨강)
	const COLORREF kProgressBack = RGB(0x3A, 0x3D, 0x44);

	COLORREF Mix(COLORREF a, COLORREF b, int pctB)
	{
		auto m = [pctB](int x, int y) { return (x * (100 - pctB) + y * pctB) / 100; };
		return RGB(m(GetRValue(a), GetRValue(b)), m(GetGValue(a), GetGValue(b)), m(GetBValue(a), GetBValue(b)));
	}

	// 둥근 사각형 (border = CLR_INVALID 이면 테두리 없음)
	void FillRound(CDC* dc, const CRect& rc, int radius, COLORREF fill, COLORREF border, int borderW = 1)
	{
		CBrush br(fill);
		CPen pen(PS_SOLID, borderW, border == CLR_INVALID ? fill : border);
		CBrush* ob = dc->SelectObject(&br);
		CPen* op = dc->SelectObject(&pen);
		dc->RoundRect(rc, CPoint(radius, radius));
		dc->SelectObject(ob);
		dc->SelectObject(op);
	}

	// 테두리만 (안은 비움)
	void FrameRound(CDC* dc, const CRect& rc, int radius, COLORREF color, int w)
	{
		CPen pen(PS_SOLID, w, color);
		CPen* op = dc->SelectObject(&pen);
		CGdiObject* ob = dc->SelectStockObject(NULL_BRUSH);
		dc->RoundRect(rc, CPoint(radius, radius));
		dc->SelectObject(ob);
		dc->SelectObject(op);
	}

	CString RatingText(int halfUnits)
	{
		CString s;
		if (halfUnits % 2)
			s.Format(L"★ %d.5", halfUnits / 2);
		else
			s.Format(L"★ %d", halfUnits / 2);
		return s;
	}
}

// ---------------------------------------------------------------------------
// 홈 화면 설정

namespace HomeConfig
{
	// 카드 줄 (기본 순서 = 이 순서)
	static const RowDef kRowDefs[] = {
		{ L"resume",   L"이어 보기",                   L"내장 플레이어가 보던 위치를 기억한 영상 (최근 재생 순, 진행 막대 · 남은 시간)" },
		{ L"recent",   L"최근 추가",                   L"파일 날짜가 최근인 영상 (7일 안이면 NEW)" },
		{ L"favactor", L"즐겨찾기 배우 신작",          L"즐겨찾기한 배우가 나온 영상 (발매일 최신 순)" },
		{ L"toprated", L"다시 보기 좋은 영상",         L"별점 4점 이상 · 마지막 재생이 30일 넘게 지났거나 기록 없음 (별점 높은 순)" },
		{ L"longago",  L"오랫동안 안 본 영상",         L"본 적은 있지만 마지막 재생이 30일 넘게 지난 영상 (오래된 순, [다시 보기 좋은 영상]이 켜져 있으면 별점 4점 이상은 그쪽에)" },
		{ L"frequent", L"자주 본 영상",                L"2번 넘게 본 영상 (재생 횟수 많은 순)" },
		{ L"favtags",  L"즐겨찾기 태그 · 컬렉션",      L"즐겨찾기한 태그 · 컬렉션마다 한 줄 (합쳐 6줄까지, 발매일 최신 순)" },
		{ L"random",   L"랜덤 추천",                   L"무작위 영상 (홈을 열 때마다 바뀜)" },
	};

	int Count() { return static_cast<int>(_countof(kRowDefs)); }
	const RowDef& Def(int i) { return kRowDefs[(std::max)(0, (std::min)(Count() - 1, i))]; }

	int Find(const CString& key)
	{
		for (int i = 0; i < Count(); ++i)
			if (key.CompareNoCase(kRowDefs[i].key) == 0)
				return i;
		return -1;
	}

	std::vector<RowSetting> DefaultRows()
	{
		std::vector<RowSetting> out;
		for (int i = 0; i < Count(); ++i)
			out.push_back({ CString(kRowDefs[i].key), true });
		return out;
	}

	std::vector<RowSetting> LoadRows()
	{
		const CString s = AfxGetApp()->GetProfileString(L"Settings", L"HomeRows", L"");
		std::vector<RowSetting> out;
		std::vector<bool> seen(Count(), false);
		int pos = 0;
		for (;;)
		{
			CString t = s.Tokenize(L",", pos);
			if (pos < 0)
				break;
			t.Trim();
			const bool off = t.Left(1) == L"!";
			if (off)
				t = t.Mid(1);
			const int d = Find(t);
			if (d < 0 || seen[d])
				continue;   // 없어진 줄 · 겹친 줄
			seen[d] = true;
			out.push_back({ CString(kRowDefs[d].key), !off });
		}
		for (int i = 0; i < Count(); ++i)
			if (!seen[i])
				out.push_back({ CString(kRowDefs[i].key), true });   // 새로 생긴 줄 (또는 처음): 맨 뒤에 켜진 채로
		return out;
	}

	void SaveRows(const std::vector<RowSetting>& rows)
	{
		CString s;
		for (const RowSetting& r : rows)
		{
			if (!s.IsEmpty())
				s += L",";
			if (!r.on)
				s += L"!";
			s += r.key;
		}
		AfxGetApp()->WriteProfileString(L"Settings", L"HomeRows", s);
	}

	bool Hero()  { return AfxGetApp()->GetProfileInt(L"Settings", L"HomeHero", 1) != 0; }
	int  HeroStyle() { return AfxGetApp()->GetProfileInt(L"Settings", L"HomeHeroStyle", 1) == 1 ? 1 : 0; }   // 기본 = 큰 이미지
	void SetHeroStyle(int style) { AfxGetApp()->WriteProfileInt(L"Settings", L"HomeHeroStyle", style == 1 ? 1 : 0); }
	int  RowStyle() { return AfxGetApp()->GetProfileInt(L"Settings", L"HomeRowStyle", 1) == 1 ? 1 : 0; }   // 기본 = 패키지 (세로)
	void SetRowStyle(int style) { AfxGetApp()->WriteProfileInt(L"Settings", L"HomeRowStyle", style == 1 ? 1 : 0); }
	bool HeroSound() { return AfxGetApp()->GetProfileInt(L"Settings", L"HomeHeroSound", 0) != 0; }
	void SetHeroSound(bool on) { AfxGetApp()->WriteProfileInt(L"Settings", L"HomeHeroSound", on ? 1 : 0); }
	bool PopupSound() { return AfxGetApp()->GetProfileInt(L"Settings", L"HomePopupSound", 0) != 0; }
	void SetPopupSound(bool on) { AfxGetApp()->WriteProfileInt(L"Settings", L"HomePopupSound", on ? 1 : 0); }
	bool HeroOverlay() { return AfxGetApp()->GetProfileInt(L"Settings", L"HomeHeroOverlay", 1) != 0; }
	void SetHeroOverlay(bool on) { AfxGetApp()->WriteProfileInt(L"Settings", L"HomeHeroOverlay", on ? 1 : 0); }
	bool HeroPreview() { return AfxGetApp()->GetProfileInt(L"Settings", L"HomeHeroPreview", 1) != 0; }
	void SetHeroPreview(bool on) { AfxGetApp()->WriteProfileInt(L"Settings", L"HomeHeroPreview", on ? 1 : 0); }
	bool Stats() { return AfxGetApp()->GetProfileInt(L"Settings", L"HomeStats", 1) != 0; }
	int  Cards()
	{
		const int n = static_cast<int>(AfxGetApp()->GetProfileInt(L"Settings", L"HomeCards", kCardsDefault));
		return (std::max)(kCardsMin, (std::min)(kCardsMax, n));
	}
	void SetHero(bool on)  { AfxGetApp()->WriteProfileInt(L"Settings", L"HomeHero", on ? 1 : 0); }
	void SetStats(bool on) { AfxGetApp()->WriteProfileInt(L"Settings", L"HomeStats", on ? 1 : 0); }
	void SetCards(int n)   { AfxGetApp()->WriteProfileInt(L"Settings", L"HomeCards", (std::max)(kCardsMin, (std::min)(kCardsMax, n))); }
}

// ---------------------------------------------------------------------------
// 배너 글자 덧창

BEGIN_MESSAGE_MAP(CHomeOverlay, CWnd)
	ON_WM_NCHITTEST()
	ON_WM_MOUSEACTIVATE()
END_MESSAGE_MAP()

bool CHomeOverlay::EnsureCreated(CWnd* owner)
{
	if (GetSafeHwnd())
		return true;
	if (!owner || !owner->GetSafeHwnd())
		return false;
	const CString cls = AfxRegisterWndClass(0, ::LoadCursor(nullptr, IDC_ARROW), nullptr, nullptr);
	return CreateEx(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, cls, L"", WS_POPUP,
		CRect(0, 0, 1, 1), owner, 0) != FALSE;
}

void CHomeOverlay::Present(HDC src, const CPoint& screenPos, const CSize& size, const CPoint& srcPos)
{
	if (!GetSafeHwnd() || size.cx <= 0 || size.cy <= 0)
		return;
	POINT pos = { screenPos.x, screenPos.y };
	SIZE sz = { size.cx, size.cy };
	POINT sp = { srcPos.x, srcPos.y };
	BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
	::UpdateLayeredWindow(GetSafeHwnd(), nullptr, &pos, &sz, src, &sp, 0, &bf, ULW_ALPHA);
	if (!IsWindowVisible())
		SetWindowPos(&CWnd::wndTop, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void CHomeOverlay::HideOverlay()
{
	if (GetSafeHwnd() && IsWindowVisible())
		ShowWindow(SW_HIDE);
}

// ---------------------------------------------------------------------------
// 홈 화면

CHomeView::~CHomeView()
{
	if (m_ovBmp)
		::DeleteObject(m_ovBmp);
}

BEGIN_MESSAGE_MAP(CHomeView, CWnd)
	ON_WM_TIMER()
	ON_WM_DESTROY()
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_SIZE()
	ON_WM_VSCROLL()
	ON_WM_MOUSEWHEEL()
	ON_WM_MOUSEHWHEEL()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_RBUTTONDOWN()
	ON_WM_MOUSEMOVE()
	ON_WM_KEYDOWN()
	ON_WM_GETDLGCODE()
	ON_WM_SETCURSOR()
	ON_MESSAGE(WM_MOUSELEAVE, &CHomeView::OnMouseLeave)
	ON_MESSAGE(WM_DARKSCROLL_SETPOS, &CHomeView::OnDarkScrollSetPos)
END_MESSAGE_MAP()

bool CHomeView::Create(CWnd* parent, UINT id)
{
	const CString cls = AfxRegisterWndClass(CS_DBLCLKS, ::LoadCursor(nullptr, IDC_ARROW), nullptr);
	if (!CWnd::CreateEx(0, cls, L"", WS_CHILD | WS_VSCROLL | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | WS_TABSTOP, CRect(0, 0, 10, 10), parent, id))   // CLIPCHILDREN: 배너 미리보기 창 위에 덮어 그리지 않음
		return false;
	m_heroSound = HomeConfig::HeroSound();   // 배너 미리보기 소리 (뮤트 버튼 - 지난번 상태)
	m_popSound = HomeConfig::PopupSound();   // 팝업 카드 미리보기 소리
	return true;   // 세로 스크롤바는 주인이 직접 그린 스크롤바(CDarkScrollBar)를 겹쳐 놓음
}

CFont* CHomeView::BaseFont()
{
	CWnd* parent = GetParent();
	return parent ? parent->GetFont() : nullptr;
}

void CHomeView::EnsureFonts()
{
	CFont* base = BaseFont();
	if (!base)
		return;
	LOGFONT lf = {};
	base->GetLogFont(&lf);
	if (m_font.GetSafeHandle() && m_fontFor == lf.lfHeight)
		return;
	m_fontFor = lf.lfHeight;
	for (CFont* f : { &m_font, &m_bold, &m_rowFont, &m_heroFont, &m_small, &m_statFont, &m_ovFont, &m_ovBold, &m_ovHero })
		f->DeleteObject();
	const LONG h = lf.lfHeight;
	LOGFONT t = lf;
	m_font.CreateFontIndirect(&t);
	t.lfWeight = FW_BOLD;
	m_bold.CreateFontIndirect(&t);
	t.lfHeight = h * 135 / 100;
	m_rowFont.CreateFontIndirect(&t);
	t.lfHeight = h * 190 / 100;
	m_heroFont.CreateFontIndirect(&t);
	t.lfHeight = h * 160 / 100;
	m_statFont.CreateFontIndirect(&t);
	t = lf;
	t.lfHeight = h * 92 / 100;
	m_small.CreateFontIndirect(&t);

	CClientDC dc(this);
	CFont* old = dc.SelectObject(&m_font);
	TEXTMETRIC tm = {};
	dc.GetTextMetrics(&tm);
	dc.SelectObject(old);
	m_u = (std::max)(10, static_cast<int>(tm.tmHeight));

	// 배너 글꼴 (모든 배너 모양 · 설명 겹쳐 표시): 각각 3pt 크게 (lfHeight 는 보통 음수 = 글자 높이 픽셀)
	{
		const int dpi = (std::max)(1, dc.GetDeviceCaps(LOGPIXELSY));
		const LONG d = ::MulDiv(3, dpi, 72);   // 배너 글꼴: 3pt 크게
		auto grow = [d](LONG v) { return v < 0 ? v - d : v + d; };
		LOGFONT o = lf;
		o.lfHeight = grow(h);
		m_ovFont.CreateFontIndirect(&o);
		o.lfWeight = FW_BOLD;
		m_ovBold.CreateFontIndirect(&o);
		o.lfHeight = grow(h * 190 / 100);
		m_ovHero.CreateFontIndirect(&o);
		CFont* prev = dc.SelectObject(&m_ovFont);
		TEXTMETRIC otm = {};
		dc.GetTextMetrics(&otm);
		dc.SelectObject(prev);
		m_ovLineH = (std::max)(10, static_cast<int>(otm.tmHeight)) * 13 / 10;
	}
}

void CHomeView::SetData(Hero&& hero, std::vector<Row>&& rows, std::vector<Stat>&& stats, bool resetScroll)
{
	const int oldSel = SelectedItem();
	if (!resetScroll)
	{
		// 같은 제목의 줄은 가로 스크롤 위치를 그대로
		for (Row& r : rows)
			for (const Row& o : m_rows)
				if (o.title == r.title)
				{
					r.scrollX = o.scrollX;
					break;
				}
	}
	m_hero = std::move(hero);
	m_rows = std::move(rows);
	m_stats = std::move(stats);
	m_selRow = m_selIdx = -1;
	if (!resetScroll && oldSel >= 0)
	{
		for (int r = 0; r < static_cast<int>(m_rows.size()) && m_selRow < 0; ++r)
			for (int i = 0; i < static_cast<int>(m_rows[r].cards.size()); ++i)
				if (m_rows[r].cards[i].item == oldSel)
				{
					m_selRow = r;
					m_selIdx = i;
					break;
				}
	}
	m_hot = Hit();
	HidePopup();   // 카드가 바뀜
	if (resetScroll)
		m_scrollY = 0;
	Relayout();
	if (GetSafeHwnd())
		Invalidate(FALSE);
}

void CHomeView::SetHeroStyle(int style)
{
	style = (style == 1) ? 1 : 0;
	if (style == m_heroStyle)
		return;
	m_heroStyle = style;
	Relayout();
	if (GetSafeHwnd())
		Invalidate(FALSE);
}

void CHomeView::SetRowStyle(int style)
{
	style = (style == 1) ? 1 : 0;
	if (style == m_rowStyle)
		return;
	m_rowStyle = style;
	HidePopup();
	for (Row& r : m_rows)
		r.scrollX = 0;   // 카드 폭이 바뀜
	Relayout();
	if (GetSafeHwnd())
		Invalidate(FALSE);
}

void CHomeView::SetHeroOverlay(bool on)
{
	if (on == m_heroOverlay)
		return;
	m_heroOverlay = on;
	Relayout();
	if (GetSafeHwnd())
		Invalidate(FALSE);
}

void CHomeView::SetHeroPreview(const CString& file)
{
	if (file.CompareNoCase(m_heroPreview) != 0)
	{
		m_heroPreview = file;
		if (m_heroPlayer.IsPlaying())
			m_heroPlayer.Stop();
	}
	UpdateHeroPreview();
}

void CHomeView::StopHeroPreview()
{
	if (m_heroPlayer.IsPlaying())
		m_heroPlayer.Stop();
	m_muteRc.SetRectEmpty();
	m_muteOv.HideOverlay();
	HideOverlay();   // 홈을 닫음 · 재생 → 글자 덧창 · 팝업 카드도
	HidePopup();
}

void CHomeView::UpdateHeroPreview()
{
	UpdateOverlay();   // 글자 덧창도 같은 때 자리 맞춤
	auto stop = [this]() { if (m_heroPlayer.IsPlaying()) m_heroPlayer.Stop(); UpdateMuteButton(); };
	if (!GetSafeHwnd() || !IsWindowVisible() || m_heroPreview.IsEmpty() || m_hero.item < 0 || m_heroCover.IsRectEmpty())
	{
		stop();
		return;
	}
	CRect rc = m_heroCover;
	rc.OffsetRect(0, -m_scrollY);
	if (m_heroStyle == 0)
		rc.DeflateRect(1, 1);   // 카드 테두리 안쪽
	CRect client;
	GetClientRect(&client);
	if (!CRect().IntersectRect(&rc, &client))
	{
		stop();   // 화면 밖으로 스크롤됨
		return;
	}
	if (!m_heroPlayer.IsPlaying() || m_heroPlayer.File().CompareNoCase(m_heroPreview) != 0)
	{
		m_heroPlayer.SetMuted(!m_heroSound || (m_popPlayer.IsPlaying() && m_popSound));   // 뮤트 버튼 상태 그대로 (팝업이 소리를 내는 중이면 끔)
		m_heroPlayer.StartAt(this, rc, m_heroPreview, TCOL(TC_THUMB));   // 여는 동안은 커버가 보이고, 열리면 영상 (남는 곳은 이미지 칸 색)
	}
	else
		m_heroPlayer.MoveTo(rc);
	UpdateMuteButton();
}

CRect CHomeView::MuteRect() const
{
	if (!m_heroPlayer.IsPlaying() || m_hero.item < 0 || m_heroCover.IsRectEmpty())
		return CRect();
	const int s = m_u * 12 / 5;   // 지름 (글자 높이 2.4배)
	const int pad = m_u;
	CRect r(m_heroCover.right - pad - s, m_heroCover.top + pad, m_heroCover.right - pad, m_heroCover.top + pad + s);
	r.OffsetRect(0, -m_scrollY);
	CRect client;
	GetClientRect(&client);
	CRect inter;
	if (!inter.IntersectRect(&r, &client) || inter != r)
		return CRect();   // 일부라도 화면 밖이면 숨김
	return r;
}

void CHomeView::OwnerMoved()
{
	// 주 창 WM_MOVE 때마다 (끄는 동안 계속): 0.15초 타이머를 기다리면 글자 그룹이 늦게 따라와 보임
	if (!GetSafeHwnd() || !IsWindowVisible())
		return;
	UpdateOverlay();
	UpdateMuteButton();
}

void CHomeView::UpdateMuteButton()
{
	if (!GetSafeHwnd())
		return;
	CWnd* top = GetTopLevelParent();
	const CRect r = (IsWindowVisible() && top && !top->IsIconic()) ? MuteRect() : CRect();
	if (r.IsRectEmpty())
	{
		m_muteRc.SetRectEmpty();
		m_muteShown.SetRectEmpty();
		m_muteOv.HideOverlay();
		KillTimer(4);
		return;
	}
	m_muteRc = r;
	CRect sr = r;
	ClientToScreen(&sr);
	const bool hot = (m_hot.kind == HIT_MUTE);
	const int sig = (hot ? 2 : 0) + (m_heroSound ? 1 : 0);
	if (sr != m_muteShown || sig != m_muteSig || !m_muteOv.GetSafeHwnd() || !m_muteOv.IsWindowVisible())
	{
		PresentMute(m_muteOv, top, sr, hot, m_heroSound);
		m_muteShown = sr;
		m_muteSig = sig;
	}
	SetTimer(4, 150, nullptr);
}

void CHomeView::PresentMute(CHomeOverlay& ov, CWnd* owner, const CRect& sr, bool hot, bool soundOn)
{
	// 반투명 어두운 동그라미 + 얇은 밝은 테두리 + 스피커 (꺼짐 = ×, 켬 = 소리 물결)
	//  GDI+ 안티앨리어싱, 32비트 미리 곱한 알파 그림을 레이어 창에 (가장자리가 영상 · 배경과 부드럽게 섞임)
	const int w = sr.Width(), h = sr.Height();
	if (w <= 0 || h <= 0 || !owner || !ov.EnsureCreated(owner))
		return;
	BITMAPINFO bi = {};
	bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
	bi.bmiHeader.biWidth = w;
	bi.bmiHeader.biHeight = -h;
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	bi.bmiHeader.biCompression = BI_RGB;
	void* bits = nullptr;
	HBITMAP bmp = ::CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
	if (!bmp || !bits)
	{
		if (bmp)
			::DeleteObject(bmp);
		return;
	}
	memset(bits, 0, static_cast<size_t>(w) * h * 4);
	{
		Gdiplus::Bitmap gb(w, h, w * 4, PixelFormat32bppPARGB, static_cast<BYTE*>(bits));
		Gdiplus::Graphics g(&gb);
		g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
		const Gdiplus::RectF circle(1.0f, 1.0f, w - 2.0f, h - 2.0f);
		Gdiplus::SolidBrush back(hot ? Gdiplus::Color(225, 0x48, 0x4C, 0x54) : Gdiplus::Color(185, 0x18, 0x1A, 0x1E));
		g.FillEllipse(&back, circle);
		Gdiplus::Pen ring(Gdiplus::Color(hot ? 230 : 150, 255, 255, 255), 1.2f);
		g.DrawEllipse(&ring, circle);
		const Gdiplus::Color c(255, 255, 255, 255);
		Gdiplus::SolidBrush br(c);
		const float cx = w / 2.0f, cy = h / 2.0f;
		const float u = (std::min)(w, h) / 2.0f * 0.5f;
		const Gdiplus::PointF pts[] = {
			{ cx - u, cy - u * 0.4f }, { cx - u * 0.45f, cy - u * 0.4f }, { cx + u * 0.1f, cy - u },
			{ cx + u * 0.1f, cy + u }, { cx - u * 0.45f, cy + u * 0.4f }, { cx - u, cy + u * 0.4f } };
		g.FillPolygon(&br, pts, 6);
		Gdiplus::Pen pen(c, (std::max)(1.5f, u * 0.18f));
		pen.SetStartCap(Gdiplus::LineCapRound);
		pen.SetEndCap(Gdiplus::LineCapRound);
		if (!soundOn)
		{
			g.DrawLine(&pen, cx + u * 0.4f, cy - u * 0.4f, cx + u, cy + u * 0.4f);
			g.DrawLine(&pen, cx + u, cy - u * 0.4f, cx + u * 0.4f, cy + u * 0.4f);
		}
		else
		{
			g.DrawArc(&pen, cx - u * 0.2f, cy - u * 0.5f, u * 0.8f, u * 1.0f, -50.0f, 100.0f);
			g.DrawArc(&pen, cx - u * 0.45f, cy - u * 0.9f, u * 1.4f, u * 1.8f, -50.0f, 100.0f);
		}
	}
	HDC mem = ::CreateCompatibleDC(nullptr);
	HGDIOBJ old = ::SelectObject(mem, bmp);
	ov.Present(mem, sr.TopLeft(), CSize(w, h), CPoint(0, 0));
	::SelectObject(mem, old);
	::DeleteDC(mem);
	::DeleteObject(bmp);
}

void CHomeView::SetHero(Hero&& hero)
{
	m_hero = std::move(hero);
	Relayout();
	if (GetSafeHwnd())
		Invalidate(FALSE);
}

int CHomeView::SelectedItem() const
{
	if (m_selRow < 0 || m_selRow >= static_cast<int>(m_rows.size()))
		return -1;
	const Row& r = m_rows[m_selRow];
	return (m_selIdx >= 0 && m_selIdx < static_cast<int>(r.cards.size())) ? r.cards[m_selIdx].item : -1;
}

void CHomeView::ScrollToTop()
{
	ScrollTo(0);
}

// ---------------------------------------------------------------------------
// 배치

void CHomeView::Relayout()
{
	if (!GetSafeHwnd())
		return;
	EnsureFonts();
	CRect client;
	GetClientRect(&client);
	const int W = client.Width();
	const int u = m_u;
	m_pad = u;
	m_cardGap = u * 3 / 4;
	m_lineH = u * 13 / 10;
	if (m_rowStyle == 1)
	{
		// 패키지: 세로 커버만 (DVD 앞표지 비율 약 1 : 1.42)
		m_cardW = u * 117 / 10;   // 글자 높이 11.7배 (예전 9배의 130%)
		m_coverH = m_cardW * 142 / 100;
		m_cardH = m_coverH;
	}
	else
	{
		m_cardW = u * 156 / 10;   // 글자 높이 15.6배 (예전 12배의 130%)
		m_coverH = m_cardW * 2 / 3;
		m_cardH = m_coverH + u + m_lineH * 3;
	}
	m_titleH = u * 2;

	int y = m_pad;
	m_heroRc.SetRectEmpty();
	m_heroCover.SetRectEmpty();
	m_btnPlay.SetRectEmpty();
	m_btnDetail.SetRectEmpty();
	m_btnNext.SetRectEmpty();
	auto placeButtons = [&](CDC& dc, int bx, int by)
	{
		// [▶ 재생] [영상 상세] [다른 추천]
		CFont* old = dc.SelectObject(&m_ovBold);
		const int btnH = u * 5 / 2;
		const int wPlay = TextFB::Width(&dc, CString(L"재생")) + u * 4;
		m_btnPlay.SetRect(bx, by, bx + wPlay, by + btnH);
		bx = m_btnPlay.right + u * 2 / 3;
		dc.SelectObject(&m_ovFont);
		const int wDetail = TextFB::Width(&dc, CString(L"영상 상세")) + u * 2;
		m_btnDetail.SetRect(bx, by, bx + wDetail, by + btnH);
		bx = m_btnDetail.right + u * 2 / 3;
		const int wNext = TextFB::Width(&dc, CString(L"다른 추천")) + u * 2;
		m_btnNext.SetRect(bx, by, bx + wNext, by + btnH);
		dc.SelectObject(old);
	};
	m_ovRc.SetRectEmpty();
	m_ovDirty = true;
	m_logoRc.SetRectEmpty();
	auto placeLogo = [&](int rightLimit)
	{
		// 제작사 이미지 칸: [다른 추천] 오른쪽 - 예전 칸(버튼 줄 가운데, 높이 = 버튼의 1.3배, 폭 = 글자 높이 12배까지)의 왼쪽 · 아래를 기준으로 2배
		//  (높이 = 버튼의 2.6배 · 폭 = 글자 높이 24배까지, 위 · 오른쪽으로 커짐)
		const int h0 = m_btnNext.Height() * 13 / 10;
		const int left = m_btnNext.right + u * 3 / 2 + 20;   // 버튼에서 조금 더 떨어지게 (20px 오른쪽으로)
		const int cy = m_btnNext.top + m_btnNext.Height() / 2;
		const int bottom = cy - h0 / 2 + h0;
		const int h = h0 * 2;
		const int right = (std::min)(rightLimit, left + u * 24);
		if (right - left < u * 3 || h <= 0)
			return;
		m_logoRc.SetRect(left, bottom - h, right, bottom);
	};
	if (OverlayMode())
	{
		// 큰 이미지 + 설명 겹쳐 표시: 이미지 왼쪽 아래에 아래에서 위로 버튼 · 고른 이유 · 배우 · 품번 줄 · 제목 · "오늘의 추천"
		const int x0 = m_pad * 2;
		const int x1 = (std::max)(x0 + u * 10, W / 2);   // 설명은 화면 폭의 반까지 (넘으면 줄바꿈)
		m_ovX0 = x0;
		m_ovX1 = x1;
		CClientDC dc(this);
		CFont* old = dc.SelectObject(&m_ovHero);
		TEXTMETRIC tm = {};
		dc.GetTextMetrics(&tm);
		const int hl = static_cast<int>(tm.tmHeight);
		{
			CRect calc(x0, 0, x1, 0);
			TextFB::DrawFmt(&dc, m_hero.title, &calc, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL | DT_CALCRECT);
			m_heroTitleH = (std::max)(hl, (std::min)(static_cast<int>(calc.Height()), hl * 2));
		}
		m_heroReasonH = 0;
		if (!m_hero.reason.IsEmpty())
		{
			dc.SelectObject(&m_ovBold);   // 굵게 (품번 줄 · 고른 이유)
			CRect calc(x0, 0, x1, 0);
			TextFB::DrawFmt(&dc, m_hero.reason, &calc, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL | DT_CALCRECT);
			m_heroReasonH = (std::max)(m_ovLineH, (std::min)(static_cast<int>(calc.Height()), m_ovLineH * 2));
		}
		dc.SelectObject(old);
		const int btnH = u * 5 / 2;
		// 글자 덩어리 높이 (아래 여백 포함): 영상마다 제목 줄 수 · 설명 줄 수 · 배우 유무가 달라도 배너 높이가 그대로이도록
		//  가장 긴 경우(제목 2줄 · 고른 이유 2줄 · 배우 줄 있음)로 잡음 - 글자는 아래에서부터 붙여 놓으므로 짧으면 위가 빔
		const int block = u * 2 + btnH + u + (m_ovLineH * 2 + u / 2) + (m_ovLineH + u / 3)
			+ m_ovLineH + u * 2 / 3 + hl * 2 + u / 3 + m_ovLineH;
		// 이미지 높이 = 아래 설명 모양의 이미지 높이 + 아래에 붙던 설명 높이 (배너 전체 높이는 같고, 설명 자리만큼 이미지가 커짐)
		const int baseH = (std::max)(u * 10, (std::min)(W * 2 / 3, static_cast<int>(client.Height()) * 70 / 100));
		const int imgH = (std::max)(block + u * 4, baseH + block);
		m_heroCover.SetRect(0, 0, W, imgH);
		const int by = imgH - u * 2 - btnH;
		placeButtons(dc, x0, by);
		placeLogo(W / 2);
		int ty = by - u;
		if (m_heroReasonH)
		{
			ty -= m_heroReasonH;
			m_ovReasonY = ty;
			ty -= u / 2;
		}
		if (!m_hero.actors.IsEmpty())
		{
			// 배우: 한 명에 한 줄 - 버튼 · 고른 이유 자리는 그대로, 늘어난 줄만큼 위쪽 글자(품번 줄 · 제목 · "오늘의 추천")가 위로 올라감 (배너 크기는 그대로)
			ty -= m_ovLineH * (std::max)(1, static_cast<int>(HeroActorLines(m_hero.actors).size()));
			m_ovActorsY = ty;
			ty -= u / 3;
		}
		ty -= m_ovLineH;
		m_ovMetaY = ty;
		ty -= u * 2 / 3;
		ty -= m_heroTitleH;
		m_ovTitleY = ty;
		ty -= u / 3;
		ty -= m_ovLineH;
		m_ovLabelY = ty;
		m_ovRc.SetRect(0, (std::max)(0, ty - u * 5), W, imgH);   // 어두운 띠는 글자 위로 조금 더
		m_heroRc.SetRect(0, 0, W, imgH);
		y = m_heroRc.bottom + u * 2;
	}
	else if (m_hero.item >= 0 && m_heroStyle == 1)
	{
		// 큰 이미지: 위쪽 전체 폭 = 커버 (좌우 여백 없이, 높이 = 폭의 2/3 · 화면 높이의 70% 중 작은 쪽), 그 아래 설명 · 버튼
		const int imgH = (std::max)(u * 10, (std::min)(W * 2 / 3, static_cast<int>(client.Height()) * 70 / 100));
		m_heroCover.SetRect(0, 0, W, imgH);
		const int x0 = m_pad * 2, x1 = (std::max)(x0 + u * 10, W / 2);   // 설명은 화면 폭의 반까지
		CClientDC dc(this);
		CFont* old = dc.SelectObject(&m_ovHero);
		TEXTMETRIC tm = {};
		dc.GetTextMetrics(&tm);
		const int hl = static_cast<int>(tm.tmHeight);
		const int textTop0 = imgH + u;               // 보통 설명 위쪽 (이미지 바로 아래)
		int ty = textTop0;
		m_heroTextTop = ty;
		ty += m_ovLineH + u / 3;                     // "오늘의 추천"
		{
			CRect calc(x0, 0, x1, 0);
			TextFB::DrawFmt(&dc, m_hero.title, &calc, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL | DT_CALCRECT);
			m_heroTitleH = (std::max)(hl, (std::min)(static_cast<int>(calc.Height()), hl * 2));
		}
		ty += m_heroTitleH + u * 2 / 3;
		ty += m_ovLineH + u / 3;                     // 품번 · 제작사 · 발매일 · 별점
		if (!m_hero.actors.IsEmpty())
			ty += m_ovLineH * (std::max)(1, static_cast<int>(HeroActorLines(m_hero.actors).size())) + u / 2;   // 한 명에 한 줄
		m_heroReasonH = 0;
		if (!m_hero.reason.IsEmpty())
		{
			dc.SelectObject(&m_ovBold);   // 굵게 (품번 줄 · 고른 이유)
			CRect calc(x0, 0, x1, 0);
			TextFB::DrawFmt(&dc, m_hero.reason, &calc, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL | DT_CALCRECT);
			m_heroReasonH = (std::max)(m_ovLineH, (std::min)(static_cast<int>(calc.Height()), m_ovLineH * 2));
		}
		dc.SelectObject(old);
		// 버튼 자리 · 배너 높이는 가장 긴 경우(제목 2줄 · 배우 줄 · 고른 이유 2줄)로 고정 → [다른 추천]으로 영상이 바뀌어도 아래 카드 줄이 움직이지 않음
		const int by = textTop0 + (m_ovLineH + u / 3) + (hl * 2 + u * 2 / 3) + (m_ovLineH + u / 3) + (m_ovLineH + u / 2) + m_ovLineH * 2 + u;
		//  글자가 그 자리(버튼 위)를 넘으면: 아래쪽은 버튼 위에 맞춰 두고 위쪽을 올림 (배우가 여러 줄일 때 - 배너 크기는 그대로)
		const int needH = (ty - textTop0) + m_heroReasonH;
		m_heroTextTop = (std::min)(textTop0, by - u - needH);
		placeButtons(dc, x0, by);
		placeLogo(W / 2);
		m_heroRc.SetRect(0, 0, W, m_btnPlay.bottom);
		y = m_heroRc.bottom + u * 2;
	}
	else if (m_hero.item >= 0)
	{
		const int heroH = (std::max)(u * 15, (std::min)(W * 30 / 100, u * 22));
		m_heroRc.SetRect(m_pad, y, (std::max)(m_pad + u * 10, W - m_pad), y + heroH);
		const int coverW = (std::min)(heroH * 16 / 9, m_heroRc.Width() * 55 / 100);
		m_heroCover.SetRect(m_heroRc.right - coverW, m_heroRc.top, m_heroRc.right, m_heroRc.bottom);
		// 버튼 (왼쪽 아래)
		CClientDC dc(this);
		placeButtons(dc, m_heroRc.left + u * 2, m_heroRc.bottom - u * 2 - u * 5 / 2);
		placeLogo(static_cast<int>(m_heroCover.left) - u);
		y = m_heroRc.bottom + u * 2;
	}

	m_rowTop.assign(m_rows.size(), 0);
	for (size_t r = 0; r < m_rows.size(); ++r)
	{
		m_rowTop[r] = y;
		y += m_titleH + m_cardH + u * 2;
	}

	m_statsTop = y;
	m_statsH = 0;
	if (!m_stats.empty())
	{
		m_statCols = (W >= u * 44) ? 4 : 2;
		const int rowsN = (static_cast<int>(m_stats.size()) + m_statCols - 1) / m_statCols;
		const int boxH = u * 4 / 3 + m_lineH * 2 + u * 2;   // 위아래 여백 + 이름 줄 + 큰 숫자 + 설명 줄
		m_statsH = rowsN * boxH + (rowsN - 1) * m_cardGap;
		y += m_statsH + m_pad;
	}
	m_contentH = y;

	for (int r = 0; r < static_cast<int>(m_rows.size()); ++r)
		m_rows[r].scrollX = (std::max)(0, (std::min)(m_rows[r].scrollX, RowMaxScroll(r)));
	UpdateScrollBar();
	UpdateHeroPreview();
}

void CHomeView::UpdateScrollBar()
{
	if (!GetSafeHwnd())
		return;
	CRect rc;
	GetClientRect(&rc);
	m_scrollY = (std::max)(0, (std::min)(m_scrollY, m_contentH - static_cast<int>(rc.Height())));
	SCROLLINFO si = { sizeof(si), SIF_RANGE | SIF_PAGE | SIF_POS | SIF_DISABLENOSCROLL };
	si.nMin = 0;
	si.nMax = (std::max)(0, m_contentH - 1);
	si.nPage = static_cast<UINT>((std::max)(1, static_cast<int>(rc.Height())));
	si.nPos = m_scrollY;
	SetScrollInfo(SB_VERT, &si, TRUE);
}

void CHomeView::ScrollTo(int y)
{
	if (!GetSafeHwnd())
		return;
	CRect rc;
	GetClientRect(&rc);
	y = (std::max)(0, (std::min)(y, m_contentH - static_cast<int>(rc.Height())));
	if (y == m_scrollY)
		return;
	m_scrollY = y;
	SetScrollPos(SB_VERT, m_scrollY, TRUE);
	Invalidate(FALSE);
	UpdateHeroPreview();   // 배너 미리보기도 같이 옮김
	CPoint pt;
	::GetCursorPos(&pt);
	ScreenToClient(&pt);
	if (rc.PtInRect(pt))
		SetHot(HitTest(pt));
}

int CHomeView::RowMaxScroll(int row) const
{
	if (row < 0 || row >= static_cast<int>(m_rows.size()) || !GetSafeHwnd())
		return 0;
	CRect rc;
	GetClientRect(&rc);
	const int n = static_cast<int>(m_rows[row].cards.size());
	const int total = n * m_cardW + (std::max)(0, n - 1) * m_cardGap;
	const int avail = static_cast<int>(rc.Width()) - m_pad * 2;
	return (std::max)(0, total - avail);
}

int CHomeView::VisibleCards() const
{
	CRect rc;
	GetClientRect(&rc);
	const int avail = static_cast<int>(rc.Width()) - m_pad * 2;
	return (std::max)(1, (avail + m_cardGap) / (std::max)(1, m_cardW + m_cardGap));
}

namespace
{
	double HomeNowMs()
	{
		static LARGE_INTEGER freq = {};
		if (!freq.QuadPart)
			::QueryPerformanceFrequency(&freq);
		LARGE_INTEGER now = {};
		::QueryPerformanceCounter(&now);
		return static_cast<double>(now.QuadPart) * 1000.0 / static_cast<double>(freq.QuadPart ? freq.QuadPart : 1);
	}
	const double kRowAnimMs = 300.0;   // 줄 넘기기 시간
}

int CHomeView::RowTarget(int row) const
{
	if (row < 0 || row >= static_cast<int>(m_rows.size()))
		return 0;
	return m_rows[row].anim ? m_rows[row].animTo : m_rows[row].scrollX;
}

void CHomeView::AnimateRow(int row, int target)
{
	if (row < 0 || row >= static_cast<int>(m_rows.size()))
		return;
	target = (std::max)(0, (std::min)(target, RowMaxScroll(row)));
	Row& r = m_rows[row];
	if (target == r.scrollX && !r.anim)
		return;
	r.animFrom = r.scrollX;   // 넘기는 중이면 지금 자리에서 새 목표로 (끊김 없이)
	r.animTo = target;
	r.animT0 = HomeNowMs();
	r.anim = true;
	SetTimer(5, 10, nullptr);
}

void CHomeView::ScrollRow(int row, int x)
{
	if (row < 0 || row >= static_cast<int>(m_rows.size()))
		return;
	x = (std::max)(0, (std::min)(x, RowMaxScroll(row)));
	if (x == m_rows[row].scrollX)
		return;
	m_rows[row].scrollX = x;
	CRect rc;
	GetClientRect(&rc);
	const int top = m_rowTop[row] - m_scrollY;
	InvalidateRect(CRect(0, top, rc.right, top + m_titleH + m_cardH + m_u), FALSE);
	CPoint pt;
	::GetCursorPos(&pt);
	ScreenToClient(&pt);
	if (rc.PtInRect(pt))
		SetHot(HitTest(pt));
}

CRect CHomeView::CardRect(int row, int idx) const
{
	if (row < 0 || row >= static_cast<int>(m_rows.size()))
		return CRect();
	const int x = m_pad + idx * (m_cardW + m_cardGap) - m_rows[row].scrollX;
	const int y = m_rowTop[row] + m_titleH - m_scrollY;
	return CRect(x, y, x + m_cardW, y + m_cardH);
}

CRect CHomeView::RowArrow(int row, bool right) const
{
	CRect rc;
	GetClientRect(&rc);
	const int s = m_u * 7 / 4;
	const int y = m_rowTop[row] - m_scrollY + (m_titleH - s) / 2 - m_u / 4;
	const int xr = static_cast<int>(rc.right) - m_pad - s;
	const int x = right ? xr : xr - s - m_u / 3;
	return CRect(x, y, x + s, y + s);
}

int CHomeView::RowAtY(int clientY) const
{
	const int y = clientY + m_scrollY;
	for (int r = 0; r < static_cast<int>(m_rows.size()); ++r)
		if (y >= m_rowTop[r] && y < m_rowTop[r] + m_titleH + m_cardH + m_u)
			return r;
	return -1;
}

CHomeView::Hit CHomeView::HitTest(CPoint pt) const
{
	Hit h;
	CRect rc;
	GetClientRect(&rc);
	if (!rc.PtInRect(pt))
		return h;
	if (!m_muteRc.IsRectEmpty() && m_muteRc.PtInRect(pt))
	{
		h.kind = HIT_MUTE;   // 배너 미리보기 뮤트 버튼
		return h;
	}
	if (m_hero.item >= 0)
	{
		const CPoint p(pt.x, pt.y + m_scrollY);
		if (m_btnPlay.PtInRect(p))   { h.kind = HIT_PLAY; return h; }
		if (m_btnDetail.PtInRect(p)) { h.kind = HIT_DETAIL; return h; }
		if (m_btnNext.PtInRect(p))   { h.kind = HIT_NEXT; return h; }
		if (m_heroCover.PtInRect(p)) { h.kind = HIT_HEROCOVER; return h; }
	}
	const int r = RowAtY(pt.y);
	if (r < 0)
		return h;
	h.row = r;
	if (RowMaxScroll(r) > 0)
	{
		if (RowArrow(r, false).PtInRect(pt)) { h.kind = HIT_LEFT; return h; }
		if (RowArrow(r, true).PtInRect(pt))  { h.kind = HIT_RIGHT; return h; }
	}
	if (pt.x < m_pad || pt.x >= rc.right - m_pad)
		return Hit();
	const int x = pt.x - m_pad + m_rows[r].scrollX;
	const int step = m_cardW + m_cardGap;
	const int idx = x / (std::max)(1, step);
	if (x % step >= m_cardW || idx < 0 || idx >= static_cast<int>(m_rows[r].cards.size()))
		return Hit();
	if (!CardRect(r, idx).PtInRect(pt))
		return Hit();
	h.kind = HIT_CARD;
	h.idx = idx;
	return h;
}

void CHomeView::InvalidateHit(const Hit& h)
{
	CRect r;
	switch (h.kind)
	{
	case HIT_CARD:   r = CardRect(h.row, h.idx); r.InflateRect(3, 3); break;
	case HIT_LEFT:   r = RowArrow(h.row, false); r.InflateRect(2, 2); break;
	case HIT_RIGHT:  r = RowArrow(h.row, true); r.InflateRect(2, 2); break;
	case HIT_PLAY:   r = m_btnPlay; r.OffsetRect(0, -m_scrollY); r.InflateRect(2, 2); break;
	case HIT_DETAIL: r = m_btnDetail; r.OffsetRect(0, -m_scrollY); r.InflateRect(2, 2); break;
	case HIT_NEXT:   r = m_btnNext; r.OffsetRect(0, -m_scrollY); r.InflateRect(2, 2); break;
	default: return;
	}
	InvalidateRect(&r, FALSE);
}

void CHomeView::SetHot(const Hit& h)
{
	if (h == m_hot)
		return;
	const Hit old = m_hot;
	m_hot = h;
	InvalidateHit(old);
	InvalidateHit(h);
	if ((old.kind == HIT_MUTE) != (h.kind == HIT_MUTE))
		UpdateMuteButton();   // 뮤트 버튼 마우스 오버 색
	auto isBtn = [](const Hit& x) { return x.kind == HIT_PLAY || x.kind == HIT_DETAIL || x.kind == HIT_NEXT; };
	if (OverlayMode() && (isBtn(old) || isBtn(h)))
	{
		m_ovDirty = true;   // 덧창의 버튼 마우스 오버 색
		UpdateOverlay();
	}
}

void CHomeView::Select(int row, int idx, bool ensureVisible)
{
	Hit oldH;
	oldH.kind = HIT_CARD;
	oldH.row = m_selRow;
	oldH.idx = m_selIdx;
	m_selRow = row;
	m_selIdx = idx;
	if (oldH.row >= 0)
		InvalidateHit(oldH);
	Hit newH = oldH;
	newH.row = row;
	newH.idx = idx;
	if (row >= 0)
		InvalidateHit(newH);
	if (ensureVisible)
		EnsureVisible(row, idx);
}

void CHomeView::EnsureVisible(int row, int idx)
{
	if (row < 0 || row >= static_cast<int>(m_rows.size()))
		return;
	CRect rc;
	GetClientRect(&rc);
	// 가로: 줄 안에서 카드가 다 보이게
	const int avail = static_cast<int>(rc.Width()) - m_pad * 2;
	const int left = idx * (m_cardW + m_cardGap);
	int sx = RowTarget(row);
	if (left < sx)
		sx = left;
	else if (left + m_cardW > sx + avail)
		sx = left + m_cardW - avail;
	AnimateRow(row, sx);   // 키보드로 옮겨도 부드럽게
	// 세로: 줄 제목부터 카드 아래까지
	const int top = m_rowTop[row] - m_u / 2;
	const int bottom = m_rowTop[row] + m_titleH + m_cardH + m_u / 2;
	if (top < m_scrollY)
		ScrollTo(top);
	else if (bottom > m_scrollY + static_cast<int>(rc.Height()))
		ScrollTo(bottom - static_cast<int>(rc.Height()));
}

void CHomeView::HeroInfoChanged()
{
	if (!GetSafeHwnd() || m_hero.item < 0)
		return;
	m_ovDirty = true;
	if (OverlayMode())
		UpdateOverlay();
	CRect r = m_heroRc;
	r.OffsetRect(0, -m_scrollY);
	InvalidateRect(&r, FALSE);
}

int CHomeView::DrawCensorMark(CDC* dc, int x, int y, int maxRight, COLORREF text)
{
	CString name;
	COLORREF color = RGB(0xA7, 0xB6, 0xC2);
	if (m_hero.item < 0 || !m_onCensorMark || !m_onCensorMark(m_hero.item, name, color) || name.IsEmpty())
		return 0;
	const int u = m_u;
	CFont* of = dc->SelectObject(&m_ovBold);
	TEXTMETRIC tm = {};
	dc->GetTextMetrics(&tm);
	const int padX = (std::max)(2, u / 3);
	const int tw = TextFB::Width(dc, name);
	const int bh = (std::min)(m_ovLineH, static_cast<int>(tm.tmHeight) + 2);
	const int bw = tw + padX * 2;
	if (x + bw > maxRight)
	{
		dc->SelectObject(of);
		return 0;
	}
	// 영상 카드처럼: 검열 색으로 채운 사각형, 글자는 반전 (어두운 색) - 해상도 마크와 같은 1px 그림자
	CRect box(x, y + (m_ovLineH - bh) / 2, x + bw, y + (m_ovLineH - bh) / 2 + bh);
	CRect sh = box;
	sh.OffsetRect(1, 1);
	dc->FillSolidRect(sh, RGB(8, 8, 8));   // 그림자 (완전한 검정이 아닌 색 - 겹쳐 표시에서 투명이 되지 않게)
	dc->FillSolidRect(box, color);
	dc->SetBkMode(TRANSPARENT);
	dc->SetTextColor(text);
	TextFB::Draw(dc, name, CRect(box.left + padX, box.top, box.right - padX + 1, box.bottom), DT_LEFT, false);   // 일본어 글꼴 대체
	dc->SelectObject(of);
	return bw + 1;
}

int CHomeView::DrawResMark(CDC* dc, int x, int y, int maxRight, COLORREF face, COLORREF inner)
{
	CString res, grade;
	if (m_hero.item < 0 || !m_onResMark || !m_onResMark(m_hero.item, res, grade) || grade.IsEmpty())
		return 0;
	if (grade == L"SD")
		face = RGB(0xB4, 0xBC, 0xC4);   // SD 는 연회색 (영상 카드와 같게)
	const int u = m_u;
	CFont* of = dc->SelectObject(&m_ovBold);
	const CSize rs = dc->GetTextExtent(res);
	const CSize gs = dc->GetTextExtent(grade);
	const int frame = (std::max)(1, u / 6);
	const int padX = (std::max)(2, u / 3);
	const int bh = (std::min)(m_ovLineH, static_cast<int>((std::max)(rs.cy, gs.cy)) + 2);
	const int darkW = rs.cx + padX * 2;
	const int goldW = gs.cx + padX * 2;
	const int bw = frame + darkW + goldW + frame;
	if (x + bw > maxRight)
	{
		dc->SelectObject(of);
		return 0;
	}
	const CRect outer(x, y + (m_ovLineH - bh) / 2, x + bw, y + (m_ovLineH - bh) / 2 + bh);
	CRect dark(outer.left + frame, outer.top + frame, outer.left + frame + darkW, outer.bottom - frame);
	CRect gold(dark.right, outer.top, outer.right, outer.bottom);
	// 왼쪽 칸은 비움 (바탕이 비침) - 테두리 · 오른쪽 칸 · 해상도 글자에 1px 그림자 (오른쪽 아래)
	//  그림자색은 완전한 검정이 아닌 색 (겹쳐 표시: 알파 고치기에서 검정 = 투명)
	const COLORREF shadow = RGB(8, 8, 8);
	auto drawShape = [&](int off, COLORREF c)
	{
		CRect o = outer, g = gold;
		o.OffsetRect(off, off);
		g.OffsetRect(off, off);
		dc->FillSolidRect(o.left, o.top, o.Width(), frame, c);                  // 위
		dc->FillSolidRect(o.left, o.bottom - frame, o.Width(), frame, c);       // 아래
		dc->FillSolidRect(o.left, o.top, frame, o.Height(), c);                 // 왼쪽
		dc->FillSolidRect(g, c);                                                // 오른쪽 칸 (오른쪽 테두리 포함)
	};
	drawShape(1, shadow);
	drawShape(0, face);
	dc->SetBkMode(TRANSPARENT);
	{
		CRect sr = dark;
		sr.OffsetRect(1, 1);
		dc->SetTextColor(shadow);
		TextFB::DrawFmt(dc, res, &sr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	}
	dc->SetTextColor(face);
	TextFB::DrawFmt(dc, res, &dark, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	dc->SetTextColor(inner);
	TextFB::DrawFmt(dc, grade, &gold, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	dc->SelectObject(of);
	return bw;
}

void CHomeView::InvalidateItem(int item)
{
	if (!GetSafeHwnd() || item < 0)
		return;
	CRect client;
	GetClientRect(&client);
	if (m_popup.GetSafeHwnd() && m_popup.IsWindowVisible() && m_popRow >= 0 && m_popRow < static_cast<int>(m_rows.size())
		&& m_popIdx >= 0 && m_popIdx < static_cast<int>(m_rows[m_popRow].cards.size()) && m_rows[m_popRow].cards[m_popIdx].item == item)
		m_popup.Invalidate(FALSE);   // 팝업 카드 커버
	if (m_hero.item == item)
	{
		CRect r = m_heroCover;
		r.OffsetRect(0, -m_scrollY);
		InvalidateRect(&r, FALSE);
	}
	for (int row = 0; row < static_cast<int>(m_rows.size()); ++row)
		for (int i = 0; i < static_cast<int>(m_rows[row].cards.size()); ++i)
		{
			if (m_rows[row].cards[i].item != item)
				continue;
			CRect r = CardRect(row, i);
			if (CRect().IntersectRect(&r, &client))
				InvalidateRect(&r, FALSE);
		}
}

// ---------------------------------------------------------------------------
// 그리기

void CHomeView::OnPaint()
{
	CPaintDC pdc(this);
	CRect client;
	GetClientRect(&client);
	if (client.IsRectEmpty())
		return;
	EnsureFonts();
	CDC dc;
	dc.CreateCompatibleDC(&pdc);
	CBitmap bmp;
	bmp.CreateCompatibleBitmap(&pdc, client.Width(), client.Height());
	CBitmap* oldBmp = dc.SelectObject(&bmp);
	CFont* oldFont = dc.SelectObject(&m_font);
	dc.SetBkMode(TRANSPARENT);
	dc.FillSolidRect(client, TCOL(TC_BACK));

	CRect clip;
	pdc.GetClipBox(&clip);
	DrawHero(&dc, client);
	for (int r = 0; r < static_cast<int>(m_rows.size()); ++r)
	{
		const int top = m_rowTop[r] - m_scrollY;
		const CRect band(0, top, client.right, top + m_titleH + m_cardH + m_u);
		if (CRect().IntersectRect(&band, &clip))
			DrawRow(&dc, r, client);
	}
	DrawStats(&dc, client);
	if (m_hero.item < 0 && m_rows.empty())
	{
		dc.SelectObject(&m_font);
		dc.SetTextColor(TCOL(TC_HINT));
		CRect t = client;
		t.bottom = (std::max)(static_cast<int>(t.top) + m_u * 6, m_statsTop - m_scrollY);
		TextFB::Draw(&dc, CString(L"홈에 보여 줄 영상이 없습니다.  [폴더 관리]에서 영상 폴더를 등록하세요."), t, DT_CENTER, true);
	}

	pdc.BitBlt(0, 0, client.Width(), client.Height(), &dc, 0, 0, SRCCOPY);
	dc.SelectObject(oldFont);
	dc.SelectObject(oldBmp);
}

void CHomeView::DrawButton(CDC* dc, const CRect& rc, const CString& text, bool primary, bool hot, bool playIcon)
{
	const int radius = m_u / 2;
	if (primary)
	{
		const COLORREF fill = hot ? Mix(TCOL(TC_ACCENT), RGB(255, 255, 255), 15) : TCOL(TC_ACCENT);
		FillRound(dc, rc, radius, fill, CLR_INVALID);
		dc->SetTextColor(RGB(255, 255, 255));
		dc->SelectObject(&m_ovBold);
	}
	else
	{
		FillRound(dc, rc, radius, hot ? TCOL(TC_HILITE) : TCOL(TC_CARD), TCOL(TC_BORDER));
		dc->SetTextColor(TCOL(TC_TEXT));
		dc->SelectObject(&m_ovFont);
	}
	CRect tr = rc;
	if (playIcon)
	{
		// ▶ 삼각형 + 글자 (가운데)
		const int tw = TextFB::Width(dc, text);
		const int s = m_u * 3 / 4;
		const int gap = m_u / 2;
		const int left = rc.left + (rc.Width() - (s + gap + tw)) / 2;
		const int cy = rc.top + rc.Height() / 2;
		POINT tri[3] = { { left, cy - s / 2 }, { left + s * 9 / 10, cy }, { left, cy + s / 2 } };
		CBrush br(RGB(255, 255, 255));
		CPen pen(PS_SOLID, 1, RGB(255, 255, 255));
		CBrush* ob = dc->SelectObject(&br);
		CPen* op = dc->SelectObject(&pen);
		dc->Polygon(tri, 3);
		dc->SelectObject(ob);
		dc->SelectObject(op);
		tr.left = left + s + gap;
		TextFB::Draw(dc, text, tr, DT_LEFT, false);
	}
	else
		TextFB::Draw(dc, text, tr, DT_CENTER, false);
}

void CHomeView::DrawArrow(CDC* dc, const CRect& rc, bool right, bool enabled, bool hot)
{
	const COLORREF back = hot && enabled ? TCOL(TC_HILITE) : TCOL(TC_CARD);
	{
		CBrush br(back);
		CPen pen(PS_SOLID, 1, TCOL(TC_BORDER));
		CBrush* ob = dc->SelectObject(&br);
		CPen* op = dc->SelectObject(&pen);
		dc->Ellipse(rc);
		dc->SelectObject(ob);
		dc->SelectObject(op);
	}
	// ‹ / › (꺾인 선)
	const COLORREF c = enabled ? TCOL(TC_TEXT) : TCOL(TC_DISABLED);
	const int s = rc.Width() / 5;
	const int cx = rc.left + rc.Width() / 2 + (right ? s / 3 : -s / 3);
	const int cy = rc.top + rc.Height() / 2;
	CPen pen(PS_SOLID, (std::max)(2, m_u / 8), c);
	CPen* op = dc->SelectObject(&pen);
	if (right)
	{
		dc->MoveTo(cx - s / 2, cy - s);
		dc->LineTo(cx + s / 2, cy);
		dc->LineTo(cx - s / 2, cy + s);
	}
	else
	{
		dc->MoveTo(cx + s / 2, cy - s);
		dc->LineTo(cx - s / 2, cy);
		dc->LineTo(cx + s / 2, cy + s);
	}
	dc->SelectObject(op);
}

void CHomeView::DrawHeroWide(CDC* dc, const CRect& client)
{
	CRect rc = m_heroRc;
	rc.OffsetRect(0, -m_scrollY);
	if (!CRect().IntersectRect(&rc, &client))
		return;
	const int u = m_u;
	// 커버: 폭 가득 (넘치는 쪽은 가운데 기준으로 자름)
	CRect cover = m_heroCover;
	cover.OffsetRect(0, -m_scrollY);
	if (CRect().IntersectRect(&cover, &client))
	{
		const int saved = dc->SaveDC();
		dc->IntersectClipRect(cover);
		if (m_onDrawCover)
			m_onDrawCover(dc, m_hero.item, cover, COVER_FILL);
		else
			dc->FillSolidRect(cover, TCOL(TC_THUMB));
		dc->RestoreDC(saved);
	}
	if (OverlayMode())
		return;   // 설명은 글자 덧창 (UpdateOverlay)
	// 아래 설명
	const int x0 = m_pad * 2, x1 = (std::max)(x0 + u * 10, static_cast<int>(client.Width()) / 2);   // 설명은 화면 폭의 반까지
	int y = m_heroTextTop - m_scrollY;
	dc->SelectObject(&m_ovBold);
	dc->SetTextColor(TCOL(TC_ACCENTTEXT));
	TextFB::Draw(dc, m_hero.label, CRect(x0, y, x1, y + m_ovLineH), DT_LEFT, true);
	y += m_ovLineH + u / 3;
	dc->SelectObject(&m_ovHero);
	dc->SetTextColor(TCOL(TC_BRIGHT));
	{
		CRect tr(x0, y, x1, y + m_heroTitleH);
		TextFB::DrawFmt(dc, m_hero.title, &tr, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL | DT_END_ELLIPSIS);
	}
	y += m_heroTitleH + u * 2 / 3;
	{
		dc->SelectObject(&m_ovBold);   // 굵게 (품번 줄 · 고른 이유)
		int x = x0;
		if (!m_hero.meta.IsEmpty())
		{
			dc->SetTextColor(RGB(255, 255, 255));   // 흰색 (품번 줄 · 배우 · 해상도 마크)
			const int w = (std::min)(TextFB::Width(dc, m_hero.meta), x1 - x);
			TextFB::Draw(dc, m_hero.meta, CRect(x, y, x + w, y + m_ovLineH), DT_LEFT, true);
			x += w + u;
		}
		{
			const int rw = DrawResMark(dc, x, y, x1, RGB(255, 255, 255), TCOL(TC_BACK));   // 발매일 오른쪽: 해상도 마크 (영상 카드와 같은 모양)
			if (rw > 0)
				x += rw + u;
			const int cw = DrawCensorMark(dc, x, y, x1, TCOL(TC_BACK));   // 그 오른쪽: 검열 정보
			if (cw > 0)
				x += cw + u;
		}
		if (m_hero.rating > 0 && x < x1)
		{
			dc->SetTextColor(kStarColor);
			TextFB::Draw(dc, RatingText(m_hero.rating), CRect(x, y, x1, y + m_ovLineH), DT_LEFT, true);
		}
		y += m_ovLineH + u / 3;
	}
	if (!m_hero.actors.IsEmpty())
	{
		dc->SelectObject(&m_ovBold);
		dc->SetTextColor(RGB(255, 255, 255));   // 흰색 (품번 줄 · 배우 · 해상도 마크)
		for (const CString& a : HeroActorLines(m_hero.actors))   // 한 명에 한 줄
		{
			TextFB::Draw(dc, a, CRect(x0, y, x1, y + m_ovLineH), DT_LEFT, true);
			y += m_ovLineH;
		}
		y += u / 2;
	}
	if (m_heroReasonH > 0)
	{
		dc->SelectObject(&m_ovBold);   // 굵게 (품번 줄 · 고른 이유)
		dc->SetTextColor(TCOL(TC_SUB));
		CRect tr(x0, y, x1, y + m_heroReasonH);
		TextFB::DrawFmt(dc, m_hero.reason, &tr, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL | DT_END_ELLIPSIS);
	}
	auto shifted = [this](CRect r) { r.OffsetRect(0, -m_scrollY); return r; };
	DrawButton(dc, shifted(m_btnPlay), L"재생", true, m_hot.kind == HIT_PLAY, true);
	DrawButton(dc, shifted(m_btnDetail), L"영상 상세", false, m_hot.kind == HIT_DETAIL, false);
	DrawButton(dc, shifted(m_btnNext), L"다른 추천", false, m_hot.kind == HIT_NEXT, false);
	{
		Gdiplus::Graphics g(dc->GetSafeHdc());
		DrawStudioLogo(g, m_scrollY);   // 버튼 오른쪽 제작사 이미지
	}
}

void CHomeView::DrawStudioLogo(Gdiplus::Graphics& g, int offY)
{
	if (m_logoRc.IsRectEmpty() || m_hero.item < 0 || !m_onStudioLogo)
		return;
	Gdiplus::Bitmap* logo = m_onStudioLogo(m_hero.item);
	if (!logo || logo->GetWidth() == 0 || logo->GetHeight() == 0)
		return;
	CRect box = m_logoRc;
	box.OffsetRect(0, -offY);
	const double lw = logo->GetWidth(), lh = logo->GetHeight();
	const double s = (std::min)(box.Width() / lw, box.Height() / lh);
	const int w = (std::max)(1, static_cast<int>(lw * s + 0.5)), h = (std::max)(1, static_cast<int>(lh * s + 0.5));
	const int x = box.left;                               // 왼쪽 맞춤 (버튼 옆)
	const int y = box.bottom - h;                         // 아래 맞춤 (위로 커짐)
	g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
	g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
	g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
	// 어두운 로고: 로고 윤곽 그대로의 흰 그림자를 오른쪽 아래 1px 에 먼저 깔아 배경과 구분 (투명한 자리는 그대로 - 사각형 판이 생기지 않음)
	EnsureLogoGlow(logo, w, h);
	if (m_glowDark && m_glow)
		g.DrawImage(m_glow.get(), x + 1, y + 1, static_cast<INT>(m_glow->GetWidth()), static_cast<INT>(m_glow->GetHeight()));
	g.DrawImage(logo, Gdiplus::Rect(x, y, w, h), 0, 0, static_cast<INT>(lw), static_cast<INT>(lh), Gdiplus::UnitPixel);
}

void CHomeView::EnsureLogoGlow(Gdiplus::Bitmap* logo, int w, int h)
{
	if (logo == m_glowSrc && w == m_glowW && h == m_glowH)
		return;
	m_glowSrc = logo;
	m_glowW = w;
	m_glowH = h;
	m_glowDark = false;
	m_glow.reset();
	if (!logo || w <= 0 || h <= 0)
		return;
	// 1) 로고를 그리는 크기로 투명 바탕에 그림
	Gdiplus::Bitmap src(w, h, PixelFormat32bppARGB);
	{
		Gdiplus::Graphics sg(&src);
		sg.Clear(Gdiplus::Color(0, 0, 0, 0));
		sg.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
		sg.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
		sg.DrawImage(logo, Gdiplus::Rect(0, 0, w, h), 0, 0, static_cast<INT>(logo->GetWidth()), static_cast<INT>(logo->GetHeight()), Gdiplus::UnitPixel);
	}
	Gdiplus::Rect all(0, 0, w, h);
	Gdiplus::BitmapData sd = {};
	if (src.LockBits(&all, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &sd) != Gdiplus::Ok)
		return;
	// 2) 어두운 로고만 (불투명한 부분의 평균 밝기 35% 미만)
	std::vector<BYTE> alpha(static_cast<size_t>(w) * h);
	double lumSum = 0.0, aSum = 0.0;
	for (int yy = 0; yy < h; ++yy)
	{
		const BYTE* row = static_cast<const BYTE*>(sd.Scan0) + static_cast<ptrdiff_t>(yy) * sd.Stride;
		for (int xx = 0; xx < w; ++xx)
		{
			const BYTE b = row[xx * 4], gch = row[xx * 4 + 1], rch = row[xx * 4 + 2], a = row[xx * 4 + 3];
			alpha[static_cast<size_t>(yy) * w + xx] = a;
			if (a > 0)
			{
				lumSum += (0.299 * rch + 0.587 * gch + 0.114 * b) / 255.0 * a;   // 밝기 (투명도 가중 평균)
				aSum += a;
			}
		}
	}
	src.UnlockBits(&sd);
	m_glowDark = (aSum > 0.0) && (lumSum / aSum < 0.35);
	if (!m_glowDark)
		return;
	// 3) 윤곽(로고의 투명도 모양 그대로)을 흰색으로 - 로고 오른쪽 아래 1px 에 깔아 1px 흰 그림자
	auto glow = std::make_unique<Gdiplus::Bitmap>(w, h, PixelFormat32bppARGB);
	Gdiplus::BitmapData gd = {};
	if (glow->LockBits(&all, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &gd) != Gdiplus::Ok)
		return;
	for (int yy = 0; yy < h; ++yy)
	{
		BYTE* row = static_cast<BYTE*>(gd.Scan0) + static_cast<ptrdiff_t>(yy) * gd.Stride;
		for (int xx = 0; xx < w; ++xx)
		{
			row[xx * 4] = 255;       // B
			row[xx * 4 + 1] = 255;   // G
			row[xx * 4 + 2] = 255;   // R
			row[xx * 4 + 3] = alpha[static_cast<size_t>(yy) * w + xx];
		}
	}
	glow->UnlockBits(&gd);
	m_glow = std::move(glow);
}

void CHomeView::DrawHero(CDC* dc, const CRect& client)
{
	if (m_hero.item < 0)
		return;
	if (m_heroStyle == 1)
	{
		DrawHeroWide(dc, client);
		return;
	}
	CRect rc = m_heroRc;
	rc.OffsetRect(0, -m_scrollY);
	if (!CRect().IntersectRect(&rc, &client))
		return;
	const int u = m_u;
	const int radius = u * 3 / 4;
	FillRound(dc, rc, radius, TCOL(TC_CARD), TCOL(TC_COMBO));

	// 오른쪽 커버 (오른쪽 모서리만 둥글게)
	CRect cover = m_heroCover;
	cover.OffsetRect(0, -m_scrollY);
	cover.DeflateRect(1, 1);
	{
		CRgn clip;
		clip.CreateRoundRectRgn(rc.left + 1, rc.top + 1, rc.right, rc.bottom, radius, radius);
		dc->SelectClipRgn(&clip);
		dc->IntersectClipRect(cover);
		if (m_onDrawCover)
			m_onDrawCover(dc, m_hero.item, cover, COVER_FIT);
		dc->SelectClipRgn(nullptr);
	}

	// 왼쪽 글자
	const int x0 = rc.left + u * 2;
	const int x1 = (std::min)(static_cast<int>(cover.left) - u * 2, static_cast<int>(client.Width()) / 2);   // 커버 왼쪽 · 화면 폭의 반까지
	if (x1 - x0 < u * 4)
		return;
	const int textBottom = m_btnPlay.top - m_scrollY - u;
	// 글자 위쪽: 보통은 배너 위에서 조금 아래 - 배우가 여러 줄이라 버튼 위를 넘으면 아래쪽(버튼 위)은 그대로 두고 위로 올림 (배너 위 끝까지)
	int y = rc.top + u * 2;
	{
		CFont* keep = dc->GetCurrentFont();
		dc->SelectObject(&m_ovHero);
		TEXTMETRIC htm = {};
		dc->GetTextMetrics(&htm);
		const int thl = static_cast<int>(htm.tmHeight);
		CRect calc(x0, 0, x1, 0);
		TextFB::DrawFmt(dc, m_hero.title, &calc, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL | DT_CALCRECT);
		int need = (m_ovLineH + u / 3) + (std::max)(thl, (std::min)(static_cast<int>(calc.Height()), thl * 2)) + u * 2 / 3 + (m_ovLineH + u / 3);
		if (!m_hero.actors.IsEmpty())
			need += m_ovLineH * (std::max)(1, static_cast<int>(HeroActorLines(m_hero.actors).size())) + u / 2;
		if (!m_hero.reason.IsEmpty())
		{
			dc->SelectObject(&m_ovBold);   // 굵게 (품번 줄 · 고른 이유)
			CRect rcalc(x0, 0, x1, 0);
			TextFB::DrawFmt(dc, m_hero.reason, &rcalc, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL | DT_CALCRECT);
			need += (std::max)(m_ovLineH, (std::min)(static_cast<int>(rcalc.Height()), m_ovLineH * 2));
		}
		dc->SelectObject(keep);
		y = (std::max)(static_cast<int>(rc.top) + u / 2, (std::min)(y, textBottom - need));
	}
	dc->SelectObject(&m_ovBold);
	dc->SetTextColor(TCOL(TC_ACCENTTEXT));
	TextFB::Draw(dc, m_hero.label, CRect(x0, y, x1, y + m_ovLineH), DT_LEFT, true);
	y += m_ovLineH + u / 3;

	// 제목: 큰 글자 두 줄까지
	dc->SelectObject(&m_ovHero);
	TEXTMETRIC tm = {};
	dc->GetTextMetrics(&tm);
	const int hl = static_cast<int>(tm.tmHeight);
	{
		CRect tr(x0, y, x1, (std::min)(y + hl * 2, textBottom));
		CRect calc = tr;
		TextFB::DrawFmt(dc, m_hero.title, &calc, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL | DT_CALCRECT);
		const int used = (std::min)(static_cast<int>(calc.Height()), static_cast<int>(tr.Height()));
		dc->SetTextColor(TCOL(TC_BRIGHT));
		TextFB::DrawFmt(dc, m_hero.title, &tr, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL | DT_END_ELLIPSIS);
		y += used + u * 2 / 3;
	}

	// 품번 · 제작사 · 발매일 + 별점
	if (y + m_ovLineH <= textBottom)
	{
		dc->SelectObject(&m_ovBold);   // 굵게 (품번 줄 · 고른 이유)
		int x = x0;
		if (!m_hero.meta.IsEmpty())
		{
			dc->SetTextColor(RGB(255, 255, 255));   // 흰색 (품번 줄 · 배우 · 해상도 마크)
			const int w = (std::min)(TextFB::Width(dc, m_hero.meta), x1 - x);
			TextFB::Draw(dc, m_hero.meta, CRect(x, y, x + w, y + m_ovLineH), DT_LEFT, true);
			x += w + u;
		}
		{
			const int rw = DrawResMark(dc, x, y, x1, RGB(255, 255, 255), TCOL(TC_BACK));   // 발매일 오른쪽: 해상도 마크 (영상 카드와 같은 모양)
			if (rw > 0)
				x += rw + u;
			const int cw = DrawCensorMark(dc, x, y, x1, TCOL(TC_BACK));   // 그 오른쪽: 검열 정보
			if (cw > 0)
				x += cw + u;
		}
		if (m_hero.rating > 0 && x < x1)
		{
			dc->SetTextColor(kStarColor);
			TextFB::Draw(dc, RatingText(m_hero.rating), CRect(x, y, x1, y + m_ovLineH), DT_LEFT, true);
		}
		y += m_ovLineH + u / 3;
	}
	if (!m_hero.actors.IsEmpty() && y + m_ovLineH <= textBottom)
	{
		dc->SelectObject(&m_ovBold);
		dc->SetTextColor(RGB(255, 255, 255));   // 흰색 (품번 줄 · 배우 · 해상도 마크)
		for (const CString& a : HeroActorLines(m_hero.actors))   // 한 명에 한 줄 (들어가는 데까지)
		{
			if (y + m_ovLineH > textBottom)
				break;
			TextFB::Draw(dc, a, CRect(x0, y, x1, y + m_ovLineH), DT_LEFT, true);
			y += m_ovLineH;
		}
		y += u / 2;
	}
	if (!m_hero.reason.IsEmpty() && y + m_ovLineH <= textBottom)
	{
		dc->SelectObject(&m_ovBold);   // 굵게 (품번 줄 · 고른 이유)
		dc->SetTextColor(TCOL(TC_SUB));
		CRect tr(x0, y, x1, textBottom);
		TextFB::DrawFmt(dc, m_hero.reason, &tr, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL | DT_END_ELLIPSIS);
	}

	// 버튼 (+ 오른쪽 제작사 이미지)
	{
		Gdiplus::Graphics g(dc->GetSafeHdc());
		DrawStudioLogo(g, m_scrollY);
	}
	auto shifted = [this](CRect r) { r.OffsetRect(0, -m_scrollY); return r; };
	if (m_btnNext.right <= x1 + u * 2)
	{
		DrawButton(dc, shifted(m_btnPlay), L"재생", true, m_hot.kind == HIT_PLAY, true);
		DrawButton(dc, shifted(m_btnDetail), L"영상 상세", false, m_hot.kind == HIT_DETAIL, false);
		DrawButton(dc, shifted(m_btnNext), L"다른 추천", false, m_hot.kind == HIT_NEXT, false);
	}
	else
		DrawButton(dc, shifted(m_btnPlay), L"재생", true, m_hot.kind == HIT_PLAY, true);   // 좁으면 [재생]만
}

void CHomeView::DrawRow(CDC* dc, int row, const CRect& client)
{
	const Row& r = m_rows[row];
	const int u = m_u;
	const int top = m_rowTop[row] - m_scrollY;
	const bool arrows = RowMaxScroll(row) > 0;
	const int titleRight = arrows ? RowArrow(row, false).left - u : client.right - m_pad;

	// 제목 + 회색 설명 (+ 몇 편)
	dc->SelectObject(&m_rowFont);
	dc->SetTextColor(TCOL(TC_BRIGHT));
	const CRect titleRc(m_pad, top, titleRight, top + m_titleH - u / 2);
	const int tw = (std::min)(TextFB::Width(dc, r.title), titleRc.Width());
	TextFB::Draw(dc, r.title, CRect(titleRc.left, titleRc.top, titleRc.left + tw, titleRc.bottom), DT_LEFT, true);
	{
		CString hint = r.hint;
		CString count;
		count.Format(L"%d편", static_cast<int>(r.cards.size()));
		hint += hint.IsEmpty() ? count : (L"  ·  " + count);
		dc->SelectObject(&m_small);
		dc->SetTextColor(TCOL(TC_SUB));
		const CRect hr(titleRc.left + tw + u, titleRc.top + u / 6, titleRc.right, titleRc.bottom);
		if (hr.Width() > u * 3)
			TextFB::Draw(dc, hint, hr, DT_LEFT, true);
	}
	if (arrows)
	{
		DrawArrow(dc, RowArrow(row, false), false, r.scrollX > 0, m_hot.kind == HIT_LEFT && m_hot.row == row);
		DrawArrow(dc, RowArrow(row, true), true, r.scrollX < RowMaxScroll(row), m_hot.kind == HIT_RIGHT && m_hot.row == row);
	}

	// 카드 (좌우 여백 밖은 자름)
	const int saved = dc->SaveDC();
	dc->IntersectClipRect(m_pad - 3, top + m_titleH - 3, client.right - m_pad + 3, top + m_titleH + m_cardH + 3);
	const int step = m_cardW + m_cardGap;
	const int first = (std::max)(0, r.scrollX / (std::max)(1, step));
	for (int i = first; i < static_cast<int>(r.cards.size()); ++i)
	{
		const CRect cr = CardRect(row, i);
		if (cr.left >= client.right)
			break;
		DrawCard(dc, row, i, cr);
	}
	dc->RestoreDC(saved);
}

void CHomeView::DrawCoverStars(CDC* dc, const CRect& cover, int rating, int bottomInset)
{
	// 별점 칩 (반 별 단위: rating 0 ~ 10): 반투명 어두운 둥근 사각형 안에 노란 별 하나 + 점수 숫자 "4.5" (배너 굵은 글꼴)
	if (rating <= 0 || cover.IsRectEmpty())
		return;
	const int u = m_u;
	CString num;
	if (rating % 2)
		num.Format(L"%d.5", rating / 2);
	else
		num.Format(L"%d", rating / 2);
	CFont* of = dc->SelectObject(&m_ovBold);
	TEXTMETRIC tm = {};
	dc->GetTextMetrics(&tm);
	const int th = static_cast<int>(tm.tmHeight);
	const int tw = TextFB::Width(dc, num);
	const int star = th;                       // 별 크기 = 글자 높이
	const int padX = (std::max)(3, u / 2), padY = (std::max)(1, u / 6), gap = (std::max)(2, u / 4);
	const int w = padX + star + gap + tw + padX;
	const int h = padY + th + padY;
	const int x0 = cover.left + u / 2;
	const int y0 = cover.bottom - bottomInset - u / 2 - h;
	if (x0 + w > cover.right || y0 < cover.top)
	{
		dc->SelectObject(of);
		return;   // 커버가 너무 작음
	}
	{
		Gdiplus::Graphics g(dc->GetSafeHdc());
		g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
		// 바탕: 반투명 어두운 둥근 사각형
		const float r = static_cast<float>((std::max)(2, u / 4));
		const float fx = static_cast<float>(x0), fy = static_cast<float>(y0), fw = static_cast<float>(w), fh = static_cast<float>(h);
		Gdiplus::GraphicsPath bg;
		bg.AddArc(fx, fy, r * 2, r * 2, 180, 90);
		bg.AddArc(fx + fw - r * 2, fy, r * 2, r * 2, 270, 90);
		bg.AddArc(fx + fw - r * 2, fy + fh - r * 2, r * 2, r * 2, 0, 90);
		bg.AddArc(fx, fy + fh - r * 2, r * 2, r * 2, 90, 90);
		bg.CloseFigure();
		Gdiplus::SolidBrush back(Gdiplus::Color(170, 0, 0, 0));
		g.FillPath(&back, &bg);
		// 별 (다섯 꼭짓점, 안쪽 반지름 0.45)
		const double R = star / 2.0 * 0.95;
		const double cx = x0 + padX + star / 2.0;
		const double cy = y0 + h / 2.0 + star * 0.04;   // 별은 무게중심이 아래라 조금 내림
		Gdiplus::PointF pts[10];
		for (int i = 0; i < 10; ++i)
		{
			const double a = -3.14159265358979 / 2.0 + i * 3.14159265358979 / 5.0;
			const double rr = (i % 2 == 0) ? R : R * 0.45;
			pts[i] = Gdiplus::PointF(static_cast<float>(cx + rr * std::cos(a)), static_cast<float>(cy + rr * std::sin(a)));
		}
		Gdiplus::SolidBrush on(Gdiplus::Color(255, GetRValue(kStarColor), GetGValue(kStarColor), GetBValue(kStarColor)));
		g.FillPolygon(&on, pts, 10);
	}
	// 점수 (흰 글자)
	dc->SetBkMode(TRANSPARENT);
	dc->SetTextColor(RGB(255, 255, 255));
	const int tx = x0 + padX + star + gap;
	TextFB::Draw(dc, num, CRect(tx, y0, tx + tw + 1, y0 + h), DT_LEFT, false);
	dc->SelectObject(of);
}

void CHomeView::DrawCard(CDC* dc, int row, int idx, const CRect& rc)
{
	const Card& c = m_rows[row].cards[idx];
	const int u = m_u;
	const int radius = u / 2;
	const bool sel = (row == m_selRow && idx == m_selIdx);
	const bool hot = (m_hot.kind == HIT_CARD && m_hot.row == row && m_hot.idx == idx);
	FillRound(dc, rc, radius, hot ? Mix(TCOL(TC_CARD), RGB(255, 255, 255), 6) : TCOL(TC_CARD), TCOL(TC_COMBO));

	// 커버 (위쪽 모서리 둥글게)
	const CRect cover(rc.left + 1, rc.top + 1, rc.right - 1, rc.top + m_coverH);
	{
		const int saved = dc->SaveDC();
		CRgn clip;
		clip.CreateRoundRectRgn(rc.left + 1, rc.top + 1, rc.right, rc.bottom, radius, radius);
		dc->SelectClipRgn(&clip, RGN_AND);
		dc->IntersectClipRect(cover);
		if (m_onDrawCover)
			m_onDrawCover(dc, c.item, cover, m_rowStyle == 1 ? COVER_PORTRAIT : COVER_FIT);
		else
			dc->FillSolidRect(cover, TCOL(TC_THUMB));
		if (c.progress >= 0.0)
		{
			const int bh = (std::max)(3, u / 4);
			const CRect bar(cover.left, cover.bottom - bh, cover.right, cover.bottom);
			dc->FillSolidRect(bar, kProgressBack);
			const double p = (std::max)(0.0, (std::min)(1.0, c.progress));
			dc->FillSolidRect(bar.left, bar.top, static_cast<int>(bar.Width() * p + 0.5), bar.Height(), kProgress);
		}
		dc->RestoreDC(saved);
	}
	if (!c.badge.IsEmpty())
	{
		dc->SelectObject(&m_small);
		const int bw = TextFB::Width(dc, c.badge) + u * 2 / 3;
		const CRect br(cover.left + u / 2, cover.top + u / 2, cover.left + u / 2 + bw, cover.top + u / 2 + u * 5 / 4);
		FillRound(dc, br, u / 3, TCOL(TC_ACCENT), CLR_INVALID);
		dc->SetTextColor(RGB(255, 255, 255));
		TextFB::Draw(dc, c.badge, br, DT_CENTER, false);
	}

	if (m_rowStyle == 1 && c.rating > 0)
	{
		// 패키지: 커버 왼쪽 아래에 별점 (별 5개 - 반 별 단위, 왼쪽 위는 NEW 자리) - 이어 보기 진행 막대가 있으면 그 위
		const int barH = (c.progress >= 0.0) ? (std::max)(3, u / 4) : 0;
		DrawCoverStars(dc, cover, c.rating, barH);
	}

	if (m_rowStyle == 1)
	{
		// 패키지: 글자 없이 커버만 (정보는 마우스를 올리면 팝업 카드)
		if (sel)
			FrameRound(dc, CRect(rc.left - 1, rc.top - 1, rc.right + 1, rc.bottom + 1), radius + 2, TCOL(TC_ACCENT), 2);
		else if (hot)
			FrameRound(dc, rc, radius, TCOL(TC_CARDHOT), 1);
		return;
	}

	// 글자 3줄: 품번 / 배우 / 별점 · 재생 횟수 · 그 줄의 정보
	const int x0 = rc.left + u * 3 / 4, x1 = rc.right - u * 3 / 4;
	int y = cover.bottom + u / 2;
	dc->SelectObject(&m_bold);
	dc->SetTextColor(TCOL(TC_BRIGHT));
	TextFB::Draw(dc, c.code, CRect(x0, y, x1, y + m_lineH), DT_LEFT, true);
	y += m_lineH;
	dc->SelectObject(&m_font);
	dc->SetTextColor(TCOL(TC_TEXT));
	TextFB::Draw(dc, c.actors, CRect(x0, y, x1, y + m_lineH), DT_LEFT, true);
	y += m_lineH;
	dc->SelectObject(&m_small);
	int x = x0;
	if (c.rating > 0)
	{
		const CString s = RatingText(c.rating);
		dc->SetTextColor(kStarColor);
		const int w = TextFB::Width(dc, s);
		TextFB::Draw(dc, s, CRect(x, y, x1, y + m_lineH), DT_LEFT, true);
		x += w + u * 2 / 3;
	}
	CString plays;
	if (c.plays > 0)
		plays.Format(L"재생 %d회", c.plays);
	else
		plays = L"안 봄";
	dc->SetTextColor(TCOL(TC_SUB));
	const int pw = TextFB::Width(dc, plays);
	if (x < x1)
		TextFB::Draw(dc, plays, CRect(x, y, x1, y + m_lineH), DT_LEFT, true);
	x += pw + u * 2 / 3;
	if (!c.extra.IsEmpty() && x < x1)
	{
		dc->SetTextColor(TCOL(TC_SUB));
		TextFB::Draw(dc, c.extra, CRect(x, y, x1, y + m_lineH), DT_RIGHT, true);
	}

	if (sel)
		FrameRound(dc, CRect(rc.left - 1, rc.top - 1, rc.right + 1, rc.bottom + 1), radius + 2, TCOL(TC_ACCENT), 2);
	else if (hot)
		FrameRound(dc, rc, radius, TCOL(TC_CARDHOT), 1);
}

void CHomeView::DrawStats(CDC* dc, const CRect& client)
{
	if (m_stats.empty())
		return;
	const int u = m_u;
	const int top = m_statsTop - m_scrollY;
	if (top > client.bottom || top + m_statsH < 0)
		return;
	const int avail = static_cast<int>(client.Width()) - m_pad * 2;
	const int boxW = (avail - (m_statCols - 1) * m_cardGap) / m_statCols;
	const int boxH = u * 4 / 3 + m_lineH * 2 + u * 2;   // 위아래 여백 + 이름 줄 + 큰 숫자 + 설명 줄
	for (int i = 0; i < static_cast<int>(m_stats.size()); ++i)
	{
		const int cx = i % m_statCols, cy = i / m_statCols;
		const CRect box(m_pad + cx * (boxW + m_cardGap), top + cy * (boxH + m_cardGap),
		                m_pad + cx * (boxW + m_cardGap) + boxW, top + cy * (boxH + m_cardGap) + boxH);
		FillRound(dc, box, u / 2, TCOL(TC_CARD), TCOL(TC_COMBO));
		const int x0 = box.left + u, x1 = box.right - u;
		int y = box.top + u * 2 / 3;
		dc->SelectObject(&m_small);
		dc->SetTextColor(TCOL(TC_SUB));
		TextFB::Draw(dc, m_stats[i].label, CRect(x0, y, x1, y + m_lineH), DT_LEFT, true);
		y += m_lineH;
		dc->SelectObject(&m_statFont);
		dc->SetTextColor(TCOL(TC_BRIGHT));
		TextFB::Draw(dc, m_stats[i].value, CRect(x0, y, x1, y + u * 2), DT_LEFT, true);
		y += u * 2;
		dc->SelectObject(&m_small);
		dc->SetTextColor(TCOL(TC_SUB));
		TextFB::Draw(dc, m_stats[i].sub, CRect(x0, y, x1, y + m_lineH), DT_LEFT, true);
	}
}

// ---------------------------------------------------------------------------
// 입력

// ---------------------------------------------------------------------------
// 패키지 모양 카드 줄: 마우스 오버 팝업 카드

bool CHomeView::EnsurePopup()
{
	if (m_popup.GetSafeHwnd())
		return true;
	CWnd* top = GetTopLevelParent();
	if (!top || !m_popup.CreatePopup(top))
		return false;
	m_popup.ModifyStyle(0, WS_CLIPCHILDREN);   // 다시 그려도 미리보기(자식 창) 위는 덮지 않음 - 미리보기는 늘 재생
	m_popup.m_back = TCOL(TC_BACK);
	m_popup.m_fadeMs = 200;          // 카드 자리에서 점점 커지며 부드럽게 나타남 (0.2초)
	m_popup.m_softShadow = true;     // 둘레에 흐린 그림자 (아래 카드 · 배경과 색이 같아도 구분되게)
	m_popup.m_interactive = true;    // 마우스를 받음: 클릭 = 고르기, 더블클릭 = 재생, 오른쪽 클릭 = 메뉴, 휠 = 홈 스크롤
	m_popup.m_onDraw = [this](CDC* dc, const CRect& rc) { DrawPopupCard(dc, rc); };
	m_popup.m_onMouse = [this](UINT msg, CPoint pt) { OnPopupMouse(msg, pt); };
	m_popup.m_onWheel = [this](WPARAM wp, LPARAM lp) { HidePopup(); SendMessage(WM_MOUSEWHEEL, wp, lp); };
	m_popup.m_onShown = [this]()
	{
		// 다 커지면 바로 미리보기 (타이머를 기다리지 않음)
		CPoint cur;
		::GetCursorPos(&cur);
		UpdatePopupPreview(cur);
	};
	return true;
}

CSize CHomeView::PopupSize() const
{
	CSize s;
	int coverH = 0;
	if (m_onPopupMetrics && m_onPopupMetrics(s, coverH))
		return s;   // 주인이 그리는 카드 (영상 [패키지] 팝업과 같은 크기)
	// 가로 카드: 폭 = 글자 높이 40배 (예전 20배의 2배), 커버 16:9 + 글자 5줄
	const int w = m_u * 40;
	return CSize(w, w * 9 / 16 + m_u + m_lineH * 5);
}

void CHomeView::HidePopup()
{
	// 보이는 것(덧창 · 팝업)을 먼저 숨기고 재생을 멈춤 - 재생 멈춤(미리보기 닫기)이 시간이 걸려 그동안 별점 리본 · 뮤트 버튼만 남아 보이지 않게
	m_popMuteOv.HideOverlay();
	m_popMuteHot = false;
	m_popZones.HideOverlay();
	m_popZonesCover = false;
	if (m_popup.GetSafeHwnd())
		m_popup.Hide();
	if (m_popPlayer.IsPlaying())
		m_popPlayer.Stop();
	ApplyAudio();   // 팝업이 소리를 내고 있었으면 배너 소리 되돌림
	m_popSelPart = -1;
	m_popHotPart = -1;
	m_popPrevPart = -2;
	m_popRow = m_popIdx = -1;
}

void CHomeView::CheckPopup()
{
	CWnd* top = GetTopLevelParent();
	GUITHREADINFO gti = { sizeof(gti) };
	const bool inMenu = ::GetGUIThreadInfo(::GetCurrentThreadId(), &gti) && (gti.flags & (GUI_INMENUMODE | GUI_POPUPMENUMODE));
	CPoint cur;
	::GetCursorPos(&cur);
	CRect wr;
	GetWindowRect(&wr);
	const bool popupShown = m_popup.GetSafeHwnd() && m_popup.IsWindowVisible();
	CRect pr;
	if (popupShown)
		m_popup.GetWindowRect(&pr);
	if (m_rowStyle != 1 || !IsWindowVisible() || !top || ::GetForegroundWindow() != top->GetSafeHwnd() || inMenu
		|| (!wr.PtInRect(cur) && !(popupShown && pr.PtInRect(cur))))
	{
		if (!inMenu)
			HidePopup();
		if (!inMenu)
			KillTimer(3);   // 마우스가 홈을 벗어남 (다시 들어오면 OnMouseMove 가 켬)
		return;
	}
	const ULONGLONG now = ::GetTickCount64();
	if (popupShown && pr.PtInRect(cur))
	{
		// 팝업 안: 유지 (카드가 스크롤로 움직였으면 닫음), 커버 위면 미리보기
		CRect card = CardRect(m_popRow, m_popIdx);
		ClientToScreen(&card);
		if (card != m_popCardScreen)
			HidePopup();
		else
		{
			UpdatePopupPreview(cur);
			if (now - m_popRepaint >= 300)
			{
				m_popRepaint = now;
				m_popup.Invalidate(FALSE);   // 영상 [패키지] 팝업처럼 (재생 시간 · 해상도를 읽는 중이었으면 다 읽은 뒤)
			}
		}
		return;
	}
	CPoint pt = cur;
	ScreenToClient(&pt);
	const Hit h = HitTest(pt);
	const int row = (h.kind == HIT_CARD) ? h.row : -1;
	const int idx = (h.kind == HIT_CARD) ? h.idx : -1;
	if (row != m_popRow || idx != m_popIdx)
	{
		// 다른 카드 (또는 카드 밖): 닫고 다시 기다림 - 보이는 것을 먼저 숨기고 재생을 멈춤 (HidePopup 과 같은 순서)
		m_popMuteOv.HideOverlay();
		m_popZones.HideOverlay();
		m_popZonesCover = false;
		if (m_popup.GetSafeHwnd())
			m_popup.Hide();
		if (m_popPlayer.IsPlaying())
			m_popPlayer.Stop();
		ApplyAudio();
		m_popSelPart = -1;
		m_popHotPart = -1;
		m_popPrevPart = -2;
		m_popRow = row;
		m_popIdx = idx;
		m_popTick = now;
		return;
	}
	if (row < 0 || now < m_popTick + 250 || popupShown || !EnsurePopup())
		return;
	// 마우스 오버 → 커버 이미지 준비 → 커지며 나타남 (빈 카드가 커지지 않게, 커버를 못 읽으면 1.5초 뒤 그냥)
	if (m_onPopupReady && !m_onPopupReady(m_rows[row].cards[idx].item) && now < m_popTick + 250 + 1500)
		return;
	CRect card = CardRect(row, idx);
	ClientToScreen(&card);
	m_popCardScreen = card;
	m_popup.SetGrowFrom(card);   // 카드 자리에서 점점 커지며 나타남
	m_popup.ShowCentered(card, PopupSize());
	// 커지는 동안 미리보기 파일을 미리 열어 둠 (멈춘 채 숨김 - 다 커지면 m_onShown → 바로 보이고 재생, 여는 시간을 기다리지 않게)
	if (m_onPreviewFile)
	{
		const CString file = m_onPreviewFile(PopupPlayItem(-1));
		m_popPlayer.SetMuted(!m_popSound);
		if (!file.IsEmpty() && m_popPlayer.StartAt(&m_popup, PopupCoverRect(), file, TCOL(TC_THUMB)))
		{
			m_popPlayer.Pause();
			m_popPrevPart = -1;
		}
	}
}

int CHomeView::PopupItem() const
{
	if (!m_popup.GetSafeHwnd() || !m_popup.IsWindowVisible() || m_popup.IsFading()
		|| m_popRow < 0 || m_popRow >= static_cast<int>(m_rows.size()) || m_popIdx < 0 || m_popIdx >= static_cast<int>(m_rows[m_popRow].cards.size()))
		return -1;
	return PopupPlayItem(-1);   // 분할 영상은 고른 파트
}

const CHomeView::Card* CHomeView::PopupCard() const
{
	if (m_popRow < 0 || m_popRow >= static_cast<int>(m_rows.size()) || m_popIdx < 0 || m_popIdx >= static_cast<int>(m_rows[m_popRow].cards.size()))
		return nullptr;
	return &m_rows[m_popRow].cards[m_popIdx];
}

int CHomeView::PopupPartAt(CPoint pt) const
{
	const Card* c = PopupCard();
	if (!c || c->parts.size() < 2)
		return -1;
	const CRect cover = PopupCoverRect();
	if (!cover.PtInRect(pt))
		return -1;
	const int n = static_cast<int>(c->parts.size());
	return (std::max)(0, (std::min)(n - 1, static_cast<int>((pt.x - cover.left) * n / (std::max)(1, cover.Width()))));
}

int CHomeView::PopupPlayItem(int part) const
{
	const Card* c = PopupCard();
	if (!c)
		return -1;
	if (part < 0)
		part = m_popSelPart;
	if (part >= 0 && part < static_cast<int>(c->parts.size()))
		return c->parts[part];
	return c->item;
}

CRect CHomeView::PopupCoverRect() const
{
	const CSize ps = PopupSize();
	CSize s;
	int coverH = 0;
	if (m_onPopupMetrics && m_onPopupMetrics(s, coverH) && coverH > 0)
		return CRect(0, 0, ps.cx, coverH);   // 주인이 그리는 카드의 커버 자리 (카드 맨 위 전체 폭)
	return CRect(2, 2, ps.cx - 2, 2 + (ps.cx - 4) * 9 / 16);   // DrawPopupCard 의 cover
}

void CHomeView::UpdatePopupPreview(CPoint screenPt)
{
	// 팝업이 다 나타나면 미리보기를 늘 재생 (마우스가 커버 밖이어도 - 나타나는 중에는 시작하지 않음)
	//  분할 영상: 커버 위면 마우스 아래 파트, 밖이면 고른 파트(없으면 첫 파트) + 커버 위 파트 칸 (마우스가 1.5초 멈추면 칸은 숨김)
	if (m_popup.IsFading())
		return;   // 커지는 중: 미리 열어 둔 미리보기는 그대로 (다 커지면 m_onShown 이 다시 부름)
	CPoint pt = screenPt;
	m_popup.ScreenToClient(&pt);
	const CRect cover = PopupCoverRect();
	const bool on = PopupCard() != nullptr;
	const int part = on ? PopupPartAt(pt) : -1;   // 커버 밖이면 -1

	// 파트 칸
	{
		const ULONGLONG now = ::GetTickCount64();
		if (screenPt != m_popMouse)
		{
			m_popMouse = screenPt;
			m_popMoveTick = now;
		}
		const bool idle = (now - m_popMoveTick >= 1500);
		const int hot = (part >= 0 && !idle) ? part : -1;
		const bool changed = (hot != m_popHotPart);
		m_popHotPart = hot;
		UpdatePopZones(changed);
	}

	if (!on || !m_onPreviewFile)
	{
		if (m_popPlayer.IsPlaying())
			m_popPlayer.Stop();
		m_popPrevPart = -2;
		UpdatePopupMute();
		ApplyAudio();
		return;
	}
	if (m_popPlayer.IsPlaying() && m_popPlayer.IsPaused())
	{
		// 커지는 동안 미리 열어 둔 것: 같은 파일이면 바로 보이고 재생
		const CString want = m_onPreviewFile(PopupPlayItem(part < 0 ? -1 : part));
		if (!want.IsEmpty() && m_popPlayer.File().CompareNoCase(want) == 0)
		{
			m_popPlayer.Resume();
			m_popPrevPart = part;
			ApplyAudio();
			UpdatePopupMute();
			return;
		}
		m_popPlayer.Stop();   // 마우스가 다른 파트 위 → 그 파트로 새로 엶
	}
	if (m_popPlayer.IsPlaying() && part == m_popPrevPart)
		return;
	const CString file = m_onPreviewFile(PopupPlayItem(part < 0 ? -1 : part));   // 분할 영상은 마우스 아래 파트
	m_popPrevPart = part;
	if (file.IsEmpty())
	{
		if (m_popPlayer.IsPlaying())
			m_popPlayer.Stop();
		UpdatePopupMute();
		ApplyAudio();
		return;
	}
	if (m_popPlayer.IsPlaying() && m_popPlayer.File().CompareNoCase(file) == 0)
		return;
	m_popPlayer.SetMuted(!m_popSound);
	m_popPlayer.StartAt(&m_popup, cover, file, TCOL(TC_THUMB));   // 여는 동안은 커버가 보임 (다른 파트로 가면 그 파트로)
	ApplyAudio();
	UpdatePopupMute();
}

CRect CHomeView::PopupMuteRect() const
{
	if (!m_popPlayer.IsPlaying() || m_popPlayer.IsPaused() || !m_popup.GetSafeHwnd() || !m_popup.IsWindowVisible() || m_popup.IsFading())
		return CRect();
	const CRect cover = PopupCoverRect();
	const int s = m_u * 12 / 5;   // 배너 버튼과 같은 크기
	const int pad = m_u * 4 / 5;
	return CRect(cover.right - pad - s, cover.top + pad, cover.right - pad, cover.top + pad + s);
}

void CHomeView::UpdatePopZones(bool redraw)
{
	// 커버 위 글자 창 (색 키 투명 창, 팝업에 딸림 - 미리보기 위에도 보임): 파트 칸 + 미리보기 재생 중이면 왼쪽 위 별점 리본
	const Card* c = PopupCard();
	const bool cover = c && m_onDrawPopupCoverOverlay && !PopupMuteRect().IsRectEmpty();   // 재생 중 (다 커진 뒤, 멈춤 아님)
	if (!c || (m_popHotPart < 0 && !cover))
	{
		m_popZonesCover = false;
		m_popZones.HideOverlay();
		return;
	}
	if (!m_popZones.m_onDraw)
		m_popZones.m_onDraw = [this](CDC* dc, const CRect& rc)
		{
			const Card* pc = PopupCard();
			if (!pc)
				return;
			if (m_onDrawPartZones && m_popHotPart >= 0)
				m_onDrawPartZones(dc, rc, static_cast<int>(pc->parts.size()), m_popHotPart, m_popSelPart < 0 ? 0 : m_popSelPart);
			if (m_popZonesCover && m_onDrawPopupCoverOverlay)
				m_onDrawPopupCoverOverlay(dc, pc->item, rc);   // 별점 리본 (파트 칸 위에)
		};
	if (cover != m_popZonesCover)
		redraw = true;
	m_popZonesCover = cover;
	CRect sr = PopupCoverRect();
	m_popup.ClientToScreen(&sr);
	m_popZones.ShowOver(&m_popup, sr);   // 팝업에 딸린 창 (팝업 위에 보임)
	if (redraw)
		m_popZones.Invalidate(FALSE);
}

void CHomeView::UpdatePopupMute()
{
	UpdatePopZones(false);   // 미리보기 재생 상태가 바뀌면 별점 리본도 (뮤트 버튼과 같은 때)
	const CRect r = PopupMuteRect();
	if (r.IsRectEmpty())
	{
		m_popMuteOv.HideOverlay();
		m_popMuteShown.SetRectEmpty();
		m_popMuteHot = false;
		return;
	}
	CRect sr = r;
	m_popup.ClientToScreen(&sr);
	const int sig = (m_popMuteHot ? 2 : 0) + (m_popSound ? 1 : 0);
	if (sr != m_popMuteShown || sig != m_popMuteSig || !m_popMuteOv.GetSafeHwnd() || !m_popMuteOv.IsWindowVisible())
	{
		PresentMute(m_popMuteOv, &m_popup, sr, m_popMuteHot, m_popSound);   // 팝업에 딸린 창 (팝업 · 미리보기 위에 보임)
		m_popMuteShown = sr;
		m_popMuteSig = sig;
	}
}

void CHomeView::ApplyAudio()
{
	const bool popupAudible = m_popPlayer.IsPlaying() && !m_popPlayer.IsPaused() && m_popSound;
	if (m_popPlayer.IsPlaying())
		m_popPlayer.SetMuted(!m_popSound);
	if (m_heroPlayer.IsPlaying())
		m_heroPlayer.SetMuted(!m_heroSound || popupAudible);   // 팝업이 소리를 내는 동안 배너는 잠시 끔 (두 소리가 겹치지 않게)
}

void CHomeView::DrawPopupCard(CDC* dc, const CRect& rc)
{
	if (m_popRow < 0 || m_popRow >= static_cast<int>(m_rows.size()) || m_popIdx < 0 || m_popIdx >= static_cast<int>(m_rows[m_popRow].cards.size()))
		return;
	const Card& c = m_rows[m_popRow].cards[m_popIdx];
	const int u = m_u;
	const int radius = u / 2;
	const bool sel = (m_popRow == m_selRow && m_popIdx == m_selIdx);
	if (m_onDrawPopupCard)
	{
		m_onDrawPopupCard(dc, PopupPlayItem(-1), c.parts, rc, sel);   // 영상 [패키지] 팝업과 같은 카드 (분할 영상은 고른 파트 - 품번 옆 순번)
		return;
	}
	CFont* oldFont = dc->SelectObject(&m_font);
	dc->SetBkMode(TRANSPARENT);
	dc->FillSolidRect(rc, TCOL(TC_BACK));
	FillRound(dc, rc, radius, TCOL(TC_CARD), sel ? TCOL(TC_ACCENT) : TCOL(TC_CARDHOT), sel ? 2 : 1);
	// 커버 (16:9, 위쪽 모서리 둥글게)
	const CRect cover(rc.left + 2, rc.top + 2, rc.right - 2, rc.top + 2 + (rc.Width() - 4) * 9 / 16);
	{
		const int saved = dc->SaveDC();
		CRgn clip;
		clip.CreateRoundRectRgn(rc.left + 2, rc.top + 2, rc.right - 1, rc.bottom - 1, radius, radius);
		dc->SelectClipRgn(&clip, RGN_AND);
		dc->IntersectClipRect(cover);
		if (m_onDrawCover)
			m_onDrawCover(dc, c.item, cover, COVER_FIT);
		else
			dc->FillSolidRect(cover, TCOL(TC_THUMB));
		if (c.progress >= 0.0)
		{
			const int bh = (std::max)(3, u / 4);
			const CRect bar(cover.left, cover.bottom - bh, cover.right, cover.bottom);
			dc->FillSolidRect(bar, kProgressBack);
			const double p = (std::max)(0.0, (std::min)(1.0, c.progress));
			dc->FillSolidRect(bar.left, bar.top, static_cast<int>(bar.Width() * p + 0.5), bar.Height(), kProgress);
		}
		dc->RestoreDC(saved);
	}
	if (!c.badge.IsEmpty())
	{
		dc->SelectObject(&m_small);
		const int bw = TextFB::Width(dc, c.badge) + u * 2 / 3;
		const CRect br(cover.left + u / 2, cover.top + u / 2, cover.left + u / 2 + bw, cover.top + u / 2 + u * 5 / 4);
		FillRound(dc, br, u / 3, TCOL(TC_ACCENT), CLR_INVALID);
		dc->SetTextColor(RGB(255, 255, 255));
		TextFB::Draw(dc, c.badge, br, DT_CENTER, false);
	}
	// 글자: 품번 / 제목 (2줄) / 배우 / 발매일 · 제작사 / 별점 · 재생 횟수 · 그 줄의 정보
	const int x0 = rc.left + u * 3 / 4, x1 = rc.right - u * 3 / 4;
	int y = cover.bottom + u / 2;
	dc->SelectObject(&m_bold);
	dc->SetTextColor(TCOL(TC_BRIGHT));
	TextFB::Draw(dc, c.code, CRect(x0, y, x1, y + m_lineH), DT_LEFT, true);
	y += m_lineH;
	dc->SelectObject(&m_font);
	if (!c.title.IsEmpty() && c.title != c.code)
	{
		dc->SetTextColor(TCOL(TC_TEXT));
		CRect tr(x0, y, x1, y + m_lineH * 2);
		TextFB::DrawFmt(dc, c.title, &tr, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL | DT_END_ELLIPSIS);
	}
	y += m_lineH * 2;
	dc->SetTextColor(TCOL(TC_TEXT));
	TextFB::Draw(dc, c.actors, CRect(x0, y, x1, y + m_lineH), DT_LEFT, true);
	y += m_lineH;
	dc->SelectObject(&m_small);
	int x = x0;
	if (c.rating > 0)
	{
		const CString s = RatingText(c.rating);
		dc->SetTextColor(kStarColor);
		TextFB::Draw(dc, s, CRect(x, y, x1, y + m_lineH), DT_LEFT, true);
		x += TextFB::Width(dc, s) + u * 2 / 3;
	}
	CString info = (c.plays > 0) ? CString() : CString(L"안 봄");
	if (c.plays > 0)
		info.Format(L"재생 %d회", c.plays);
	for (const CString* s : { &c.release, &c.studio })
		if (!s->IsEmpty())
			info += L"  ·  " + *s;
	if (!c.extra.IsEmpty() && c.extra != c.release)
		info += L"  ·  " + c.extra;
	dc->SetTextColor(TCOL(TC_SUB));
	if (x < x1)
		TextFB::Draw(dc, info, CRect(x, y, x1, y + m_lineH), DT_LEFT, true);
	dc->SelectObject(oldFont);
}

void CHomeView::OnPopupMouse(UINT msg, CPoint pt)
{
	const int row = m_popRow, idx = m_popIdx;
	if (row < 0 || row >= static_cast<int>(m_rows.size()) || idx < 0 || idx >= static_cast<int>(m_rows[row].cards.size()))
		return;
	// 뮤트 버튼 (팝업 커버 오른쪽 위): 소리 켬 / 끔 - 고르기 · 재생은 하지 않음
	const CRect mr = PopupMuteRect();
	const bool onMute = !mr.IsRectEmpty() && mr.PtInRect(pt);
	if (msg == WM_MOUSEMOVE)
	{
		if (onMute != m_popMuteHot)
		{
			m_popMuteHot = onMute;
			UpdatePopupMute();   // 마우스 오버 색 · 아이콘
		}
		return;
	}
	if (onMute)
	{
		if (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONDBLCLK)
		{
			m_popSound = !m_popSound;   // 다음 팝업 · 다음 실행에도 그대로
			HomeConfig::SetPopupSound(m_popSound);
			ApplyAudio();
			UpdatePopupMute();   // 마우스 오버 색 · 아이콘
		}
		return;
	}
	// 분할 영상: 커버 위 파트 칸을 누르면 그 파트 (영상 [패키지] 팝업과 같게)
	auto select = [&]()
	{
		const int z = PopupPartAt(pt);
		if (z >= 0)
			m_popSelPart = z;
		Select(row, idx, false);
		SetFocus();   // 키보드는 홈으로
		m_popup.Invalidate(FALSE);   // 선택 테두리 · 품번 옆 순번
		if (m_popZones.GetSafeHwnd())
			m_popZones.Invalidate(FALSE);   // 고른 파트 파란 줄
	};
	switch (msg)
	{
	case WM_LBUTTONDOWN:
		select();
		break;
	case WM_LBUTTONDBLCLK:
	{
		select();
		const int item = PopupPlayItem(-1);   // 고른 파트 (분할 아니면 그 영상)
		HidePopup();
		if (m_onPlay) { const auto f = m_onPlay; f(item); }
		break;
	}
	case WM_RBUTTONUP:
	{
		select();
		CPoint screen;
		::GetCursorPos(&screen);
		if (m_onContext) { const auto f = m_onContext; f(PopupPlayItem(-1), screen); }
		break;
	}
	}
}

// ---------------------------------------------------------------------------
// 설명 겹쳐 표시 (큰 이미지 배너)

void CHomeView::DrawOverlayContent(CDC* dc, int offY)
{
	const int u = m_u;
	const int x0 = m_ovX0, x1 = m_ovX1;
	auto line = [&](const CString& text, int y, int h, COLORREF color, bool multi)
	{
		// 글자 + 1px 그림자 (밝은 장면 위에서도 읽히게 - 그림자는 완전한 검정이 아닌 색: 알파 고치기에서 불투명으로)
		CRect sr(x0 + 1, y - offY + 1, x1 + 1, y - offY + 1 + h);
		CRect tr(x0, y - offY, x1, y - offY + h);
		dc->SetTextColor(RGB(8, 8, 8));
		if (multi)
		{
			TextFB::DrawFmt(dc, text, &sr, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL | DT_END_ELLIPSIS);
			dc->SetTextColor(color);
			TextFB::DrawFmt(dc, text, &tr, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL | DT_END_ELLIPSIS);
		}
		else
		{
			TextFB::Draw(dc, text, sr, DT_LEFT, true);
			dc->SetTextColor(color);
			TextFB::Draw(dc, text, tr, DT_LEFT, true);
		}
	};
	dc->SetBkMode(TRANSPARENT);
	dc->SelectObject(&m_ovBold);
	line(m_hero.label, m_ovLabelY, m_ovLineH, TCOL(TC_ACCENTTEXT), false);
	dc->SelectObject(&m_ovHero);
	line(m_hero.title, m_ovTitleY, m_heroTitleH, RGB(255, 255, 255), true);
	{
		dc->SelectObject(&m_ovBold);   // 굵게 (품번 줄 · 고른 이유)
		CString meta = m_hero.meta;
		const int mw = meta.IsEmpty() ? 0 : (std::min)(TextFB::Width(dc, meta), x1 - x0);
		const int y = m_ovMetaY - offY;
		if (!meta.IsEmpty())
		{
			dc->SetTextColor(RGB(8, 8, 8));
			TextFB::Draw(dc, meta, CRect(x0 + 1, y + 1, x0 + mw + 1, y + 1 + m_ovLineH), DT_LEFT, true);
			dc->SetTextColor(RGB(255, 255, 255));   // 흰색 (품번 줄 · 배우 · 해상도 마크)
			TextFB::Draw(dc, meta, CRect(x0, y, x0 + mw, y + m_ovLineH), DT_LEFT, true);
		}
		int rx = x0 + (mw ? mw + u : 0);
		{
			const int rw = DrawResMark(dc, rx, y, x1, RGB(255, 255, 255), RGB(0x22, 0x26, 0x2A));   // 발매일 오른쪽: 해상도 마크 (등급 글자는 검정이 아닌 어두운 색 - 투명이 되지 않게)
			if (rw > 0)
				rx += rw + u;
			const int cw = DrawCensorMark(dc, rx, y, x1, RGB(0x22, 0x26, 0x2A));   // 그 오른쪽: 검열 정보 (글자는 검정이 아닌 어두운 색)
			if (cw > 0)
				rx += cw + u;
		}
		if (m_hero.rating > 0)
		{
			const int sx = rx;
			dc->SetTextColor(RGB(8, 8, 8));
			TextFB::Draw(dc, RatingText(m_hero.rating), CRect(sx + 1, y + 1, x1 + 1, y + 1 + m_ovLineH), DT_LEFT, true);
			dc->SetTextColor(kStarColor);
			TextFB::Draw(dc, RatingText(m_hero.rating), CRect(sx, y, x1, y + m_ovLineH), DT_LEFT, true);
		}
	}
	if (!m_hero.actors.IsEmpty())
	{
		dc->SelectObject(&m_ovBold);
		int ay = m_ovActorsY;
		for (const CString& a : HeroActorLines(m_hero.actors))   // 한 명에 한 줄
		{
			line(a, ay, m_ovLineH, RGB(255, 255, 255), false);
			ay += m_ovLineH;
		}
	}
	if (m_heroReasonH > 0)
	{
		dc->SelectObject(&m_ovBold);   // 굵게 (품번 줄 · 고른 이유)
		line(m_hero.reason, m_ovReasonY, m_heroReasonH, RGB(0xC8, 0xCB, 0xD0), true);
	}
	auto shifted = [offY](CRect r) { r.OffsetRect(0, -offY); return r; };
	DrawButton(dc, shifted(m_btnPlay), L"재생", true, m_hot.kind == HIT_PLAY, true);
	DrawButton(dc, shifted(m_btnDetail), L"영상 상세", false, m_hot.kind == HIT_DETAIL, false);
	DrawButton(dc, shifted(m_btnNext), L"다른 추천", false, m_hot.kind == HIT_NEXT, false);
}

void CHomeView::RenderOverlay()
{
	m_ovDirty = false;
	m_ovShownOk = false;
	const int w = m_ovRc.Width(), h = m_ovRc.Height();
	if (w <= 0 || h <= 0)
		return;
	if (!m_ovBmp || m_ovBmpSize != CSize(w, h))
	{
		if (m_ovBmp)
			::DeleteObject(m_ovBmp);
		BITMAPINFO bi = {};
		bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
		bi.bmiHeader.biWidth = w;
		bi.bmiHeader.biHeight = -h;   // 위에서 아래로
		bi.bmiHeader.biPlanes = 1;
		bi.bmiHeader.biBitCount = 32;
		bi.bmiHeader.biCompression = BI_RGB;
		m_ovBits = nullptr;
		m_ovBmp = ::CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &m_ovBits, nullptr, 0);
		m_ovBmpSize = CSize(w, h);
		if (!m_ovBmp || !m_ovBits)
		{
			if (m_ovBmp)
				::DeleteObject(m_ovBmp);
			m_ovBmp = nullptr;
			return;
		}
	}
	// 어두운 띠: 위는 투명 → 아래로 갈수록 검게 (미리 곱한 알파 - 검정이므로 색은 0)
	BYTE* px = static_cast<BYTE*>(m_ovBits);
	for (int y = 0; y < h; ++y)
	{
		const double t = (h > 1) ? static_cast<double>(y) / (h - 1) : 1.0;
		const BYTE a = static_cast<BYTE>(215.0 * std::pow(t, 1.4) + 0.5);
		DWORD* row = reinterpret_cast<DWORD*>(px + static_cast<size_t>(y) * w * 4);
		const DWORD v = static_cast<DWORD>(a) << 24;
		for (int x = 0; x < w; ++x)
			row[x] = v;
	}
	// 글자 · 버튼 (GDI 는 알파를 0 으로 씀 → 그린 곳만 아래에서 불투명으로 고침)
	{
		CDC dc;
		dc.CreateCompatibleDC(nullptr);
		HGDIOBJ oldBmp = ::SelectObject(dc.GetSafeHdc(), m_ovBmp);
		CFont* oldFont = dc.SelectObject(&m_font);
		DrawOverlayContent(&dc, m_ovRc.top);
		dc.SelectObject(oldFont);
		::SelectObject(dc.GetSafeHdc(), oldBmp);
	}
	::GdiFlush();
	DWORD* p = static_cast<DWORD*>(m_ovBits);
	const size_t n = static_cast<size_t>(w) * h;
	for (size_t i = 0; i < n; ++i)
		if ((p[i] & 0xFF000000u) == 0 && (p[i] & 0x00FFFFFFu) != 0)
			p[i] |= 0xFF000000u;
	// 제작사 이미지 (투명한 곳이 있는 그림이라 GDI+ 로 미리 곱한 알파 그대로 합성)
	{
		Gdiplus::Bitmap gb(w, h, w * 4, PixelFormat32bppPARGB, static_cast<BYTE*>(m_ovBits));
		Gdiplus::Graphics g(&gb);
		DrawStudioLogo(g, m_ovRc.top);
	}
}

void CHomeView::HideOverlay()
{
	m_overlay.HideOverlay();
	m_ovShownOk = false;
	if (GetSafeHwnd())
		KillTimer(2);
}

void CHomeView::UpdateOverlay()
{
	if (!GetSafeHwnd() || !OverlayMode() || !IsWindowVisible() || m_ovRc.IsRectEmpty())
	{
		HideOverlay();
		return;
	}
	CWnd* top = GetTopLevelParent();
	if (!top || top->IsIconic())
	{
		HideOverlay();
		return;
	}
	CRect client;
	GetClientRect(&client);
	CRect full = m_ovRc;
	full.OffsetRect(0, -m_scrollY);
	CRect vis;
	if (!vis.IntersectRect(&full, &client))
	{
		HideOverlay();   // 스크롤로 화면 밖
		return;
	}
	if (m_ovDirty || !m_ovBmp)
		RenderOverlay();
	if (!m_ovBmp)
		return;
	CPoint scr = vis.TopLeft();
	ClientToScreen(&scr);
	const CPoint src(vis.left - full.left, vis.top - full.top);
	const CSize size = vis.Size();
	if (m_ovShownOk && scr == m_ovPos && src == m_ovSrc && size == m_ovSize && m_overlay.GetSafeHwnd() && m_overlay.IsWindowVisible())
		return;   // 그대로
	if (m_ovShownOk && src == m_ovSrc && size == m_ovSize && m_overlay.GetSafeHwnd() && m_overlay.IsWindowVisible())
	{
		// 자리만 바뀜 (주 창 이동): 그림은 그대로 두고 창만 옮김 - 빠름
		m_overlay.SetWindowPos(nullptr, scr.x, scr.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
		m_ovPos = scr;
		SetTimer(2, 150, nullptr);
		return;
	}
	if (!m_overlay.EnsureCreated(top))
		return;
	HDC mem = ::CreateCompatibleDC(nullptr);
	HGDIOBJ old = ::SelectObject(mem, m_ovBmp);
	m_overlay.Present(mem, scr, size, src);
	::SelectObject(mem, old);
	::DeleteDC(mem);
	m_ovPos = scr;
	m_ovSrc = src;
	m_ovSize = size;
	m_ovShownOk = true;
	SetTimer(2, 150, nullptr);   // 주 창을 옮기거나 · 최소화 · 홈을 닫으면 따라감
}

void CHomeView::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == 2)
	{
		UpdateOverlay();
		return;
	}
	if (nIDEvent == 3)
	{
		CheckPopup();
		return;
	}
	if (nIDEvent == 4)
	{
		UpdateMuteButton();   // 주 창 이동 · 최소화 · 홈 닫음 따라감
		return;
	}
	if (nIDEvent == 5)
	{
		// 줄 부드럽게 넘기기 (고해상도 시각으로 진행 - ease-out)
		const double now = HomeNowMs();
		bool any = false;
		for (int r = 0; r < static_cast<int>(m_rows.size()); ++r)
		{
			Row& row = m_rows[r];
			if (!row.anim)
				continue;
			const double t = (std::min)(1.0, (now - row.animT0) / kRowAnimMs);
			const double e = 1.0 - (1.0 - t) * (1.0 - t) * (1.0 - t);
			const int x = static_cast<int>(row.animFrom + (row.animTo - row.animFrom) * e + (row.animTo >= row.animFrom ? 0.5 : -0.5));
			if (t >= 1.0)
				row.anim = false;
			ScrollRow(r, t >= 1.0 ? row.animTo : x);
			if (row.anim)
				any = true;
		}
		if (!any)
			KillTimer(5);
		return;
	}
	CWnd::OnTimer(nIDEvent);
}

void CHomeView::OnDestroy()
{
	m_glow.reset();   // GDI+ 를 끄기 전에 (창이 닫힐 때)
	m_glowSrc = nullptr;
	HidePopup();
	if (m_popZones.GetSafeHwnd())
		m_popZones.DestroyWindow();
	if (m_muteOv.GetSafeHwnd())
		m_muteOv.DestroyWindow();
	if (m_popMuteOv.GetSafeHwnd())
		m_popMuteOv.DestroyWindow();
	if (m_popup.GetSafeHwnd())
		m_popup.DestroyWindow();
	HideOverlay();
	if (m_overlay.GetSafeHwnd())
		m_overlay.DestroyWindow();
	CWnd::OnDestroy();
}

void CHomeView::OnSize(UINT nType, int cx, int cy)
{
	CWnd::OnSize(nType, cx, cy);
	Relayout();
	Invalidate(FALSE);
}

void CHomeView::OnVScroll(UINT nSBCode, UINT /*nPos*/, CScrollBar* /*pScrollBar*/)
{
	CRect rc;
	GetClientRect(&rc);
	SCROLLINFO si = { sizeof(si), SIF_TRACKPOS };
	GetScrollInfo(SB_VERT, &si);
	int y = m_scrollY;
	switch (nSBCode)
	{
	case SB_LINEUP:   y -= m_u * 3; break;
	case SB_LINEDOWN: y += m_u * 3; break;
	case SB_PAGEUP:   y -= rc.Height(); break;
	case SB_PAGEDOWN: y += rc.Height(); break;
	case SB_THUMBTRACK:
	case SB_THUMBPOSITION: y = si.nTrackPos; break;
	case SB_TOP:    y = 0; break;
	case SB_BOTTOM: y = m_contentH; break;
	}
	ScrollTo(y);
}

LRESULT CHomeView::OnDarkScrollSetPos(WPARAM wParam, LPARAM lParam)
{
	if (lParam == 0)
		ScrollTo(static_cast<int>(wParam));
	return 0;
}

BOOL CHomeView::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	ScreenToClient(&pt);
	if (nFlags & MK_SHIFT)
	{
		// Shift + 휠: 커서 아래 줄을 가로로
		const int row = RowAtY(pt.y);
		if (row >= 0)
			AnimateRow(row, RowTarget(row) - zDelta * (m_cardW + m_cardGap) / WHEEL_DELTA);
		return TRUE;
	}
	ScrollTo(m_scrollY - zDelta * m_u * 6 / WHEEL_DELTA);
	return TRUE;
}

void CHomeView::OnMouseHWheel(UINT /*nFlags*/, short zDelta, CPoint pt)
{
	ScreenToClient(&pt);
	const int row = RowAtY(pt.y);
	if (row >= 0)
		AnimateRow(row, RowTarget(row) + zDelta * m_cardW / WHEEL_DELTA);
}

void CHomeView::OnLButtonDown(UINT nFlags, CPoint point)
{
	SetFocus();
	const Hit h = HitTest(point);
	switch (h.kind)
	{
	case HIT_CARD:
		Select(h.row, h.idx, false);
		break;
	case HIT_LEFT:
		AnimateRow(h.row, RowTarget(h.row) - VisibleCards() * (m_cardW + m_cardGap));   // 부드럽게 한 화면
		break;
	case HIT_RIGHT:
		AnimateRow(h.row, RowTarget(h.row) + VisibleCards() * (m_cardW + m_cardGap));
		break;
	case HIT_MUTE:
		m_heroSound = !m_heroSound;   // 소리 켬 / 끔 (다음 실행 · 다른 추천에도 그대로)
		ApplyAudio();
		HomeConfig::SetHeroSound(m_heroSound);
		UpdateMuteButton();   // 아이콘 (× / 소리 물결)
		return;
	case HIT_PLAY:
		if (m_onPlay) { const auto f = m_onPlay; f(m_hero.item); }
		return;
	case HIT_DETAIL:
		if (m_onDetail) { const auto f = m_onDetail; f(m_hero.item); }
		return;
	case HIT_NEXT:
		if (m_onNextHero) { const auto f = m_onNextHero; f(); }
		return;
	default:
		break;
	}
	CWnd::OnLButtonDown(nFlags, point);
}

void CHomeView::OnLButtonDblClk(UINT nFlags, CPoint point)
{
	const Hit h = HitTest(point);
	if (h.kind == HIT_CARD)
	{
		Select(h.row, h.idx, false);
		if (m_onPlay) { const auto f = m_onPlay; f(m_rows[h.row].cards[h.idx].item); }
		return;
	}
	if (h.kind == HIT_MUTE)
	{
		OnLButtonDown(nFlags, point);   // 빨리 두 번 = 두 번 바꿈 (재생하지 않음)
		return;
	}
	if (h.kind == HIT_HEROCOVER)
	{
		if (m_onPlay) { const auto f = m_onPlay; f(m_hero.item); }
		return;
	}
	if (h.kind == HIT_LEFT || h.kind == HIT_RIGHT)
	{
		OnLButtonDown(nFlags, point);   // 화살표를 빨리 두 번 누름 = 두 번 넘김
		return;
	}
	CWnd::OnLButtonDblClk(nFlags, point);
}

void CHomeView::OnRButtonDown(UINT /*nFlags*/, CPoint point)
{
	SetFocus();
	const Hit h = HitTest(point);
	int item = -1;
	if (h.kind == HIT_CARD)
	{
		Select(h.row, h.idx, false);
		item = m_rows[h.row].cards[h.idx].item;
	}
	else if (h.kind == HIT_HEROCOVER)
		item = m_hero.item;
	CPoint screen = point;
	ClientToScreen(&screen);
	if (m_onContext) { const auto f = m_onContext; f(item, screen); }
}

void CHomeView::OnMouseMove(UINT nFlags, CPoint point)
{
	SetHot(HitTest(point));
	if (m_rowStyle == 1)
		SetTimer(3, 60, nullptr);   // 패키지: 마우스 오버 팝업 카드
	if (!m_tracking)
	{
		TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, GetSafeHwnd(), 0 };
		m_tracking = ::TrackMouseEvent(&tme) != FALSE;
	}
	CWnd::OnMouseMove(nFlags, point);
}

LRESULT CHomeView::OnMouseLeave(WPARAM, LPARAM)
{
	m_tracking = false;
	SetHot(Hit());
	return 0;
}

BOOL CHomeView::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
	if (nHitTest == HTCLIENT)
	{
		CPoint pt;
		::GetCursorPos(&pt);
		ScreenToClient(&pt);
		const Hit h = HitTest(pt);
		if (h.kind == HIT_PLAY || h.kind == HIT_DETAIL || h.kind == HIT_NEXT || h.kind == HIT_LEFT || h.kind == HIT_RIGHT || h.kind == HIT_MUTE)
		{
			::SetCursor(::LoadCursor(nullptr, IDC_HAND));
			return TRUE;
		}
	}
	return CWnd::OnSetCursor(pWnd, nHitTest, message);
}

void CHomeView::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	CRect rc;
	GetClientRect(&rc);
	const int rows = static_cast<int>(m_rows.size());
	auto selectFirst = [&]()
	{
		for (int r = 0; r < rows; ++r)
			if (!m_rows[r].cards.empty())
			{
				// 지금 화면에 보이는 첫 카드부터
				const int step = m_cardW + m_cardGap;
				const int i = (std::min)(static_cast<int>(m_rows[r].cards.size()) - 1, (m_rows[r].scrollX + step - 1) / (std::max)(1, step));
				Select(r, i, true);
				return;
			}
	};
	switch (nChar)
	{
	case VK_LEFT:
	case VK_RIGHT:
		if (m_selRow < 0)
			selectFirst();
		else
		{
			const int n = static_cast<int>(m_rows[m_selRow].cards.size());
			const int i = (std::max)(0, (std::min)(n - 1, m_selIdx + (nChar == VK_RIGHT ? 1 : -1)));
			Select(m_selRow, i, true);
		}
		return;
	case VK_UP:
	case VK_DOWN:
		if (m_selRow < 0)
		{
			selectFirst();
			return;
		}
		{
			int r = m_selRow;
			const int d = (nChar == VK_DOWN) ? 1 : -1;
			do { r += d; } while (r >= 0 && r < rows && m_rows[r].cards.empty());
			if (r < 0)
			{
				ScrollTo(0);   // 맨 위 줄에서 위: 배너가 보이게
				return;
			}
			if (r >= rows)
			{
				ScrollTo(m_contentH);   // 맨 아래 줄에서 아래: 한눈에 보기가 보이게
				return;
			}
			// 같은 화면 위치 근처의 카드
			const int step = m_cardW + m_cardGap;
			const int screenX = m_selIdx * step - m_rows[m_selRow].scrollX;
			const int i = (std::max)(0, (std::min)(static_cast<int>(m_rows[r].cards.size()) - 1, (screenX + m_rows[r].scrollX + step / 2) / (std::max)(1, step)));
			Select(r, i, true);
		}
		return;
	case VK_RETURN:
	case VK_SPACE:
		if (SelectedItem() >= 0 && m_onPlay)
		{
			const auto f = m_onPlay;
			f(SelectedItem());
		}
		return;
	case VK_PRIOR: ScrollTo(m_scrollY - rc.Height()); return;
	case VK_NEXT:  ScrollTo(m_scrollY + rc.Height()); return;
	case VK_HOME:  ScrollTo(0); return;
	case VK_END:   ScrollTo(m_contentH); return;
	case VK_F5:
		if (m_onRefresh) { const auto f = m_onRefresh; f(); }
		return;
	case VK_APPS:
		if (SelectedItem() >= 0 && m_onContext)
		{
			CRect cr = CardRect(m_selRow, m_selIdx);
			CPoint pt = cr.CenterPoint();
			ClientToScreen(&pt);
			const auto f = m_onContext;
			f(SelectedItem(), pt);
		}
		return;
	}
	CWnd::OnKeyDown(nChar, nRepCnt, nFlags);
}
