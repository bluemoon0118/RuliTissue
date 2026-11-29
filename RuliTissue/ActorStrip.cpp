#include "pch.h"
#include "TextDraw.h"   // TextFB::DrawFmt (일본 신자체 한자 대체 · 크기 보정)
#include "ActorStrip.h"
#include <cmath>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BEGIN_MESSAGE_MAP(CActorStrip, CWnd)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_SIZE()
	ON_WM_MOUSEWHEEL()
	ON_WM_MOUSEHWHEEL()
	ON_WM_MOUSEMOVE()
	ON_MESSAGE(WM_MOUSELEAVE, &CActorStrip::OnMouseLeave)
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_CAPTURECHANGED()
END_MESSAGE_MAP()

bool CActorStrip::Create(CWnd* parent, UINT id)
{
	const CString cls = AfxRegisterWndClass(CS_DBLCLKS, ::LoadCursor(nullptr, IDC_ARROW), nullptr);
	if (!CWnd::Create(cls, L"", WS_CHILD, CRect(0, 0, 100, 100), parent, id))
		return false;
	if (m_tip.Create(this, TTS_ALWAYSTIP | TTS_NOPREFIX))
	{
		m_tip.AddTool(this, L"");
		m_tip.SetMaxTipWidth(600);
		m_tip.Activate(TRUE);
	}
	return true;
}

void CActorStrip::SetColors(COLORREF back, COLORREF text, COLORREF bar, COLORREF thumb)
{
	m_back = back;
	m_text = text;
	m_bar = bar;
	m_thumb = thumb;
	if (GetSafeHwnd())
		Invalidate(FALSE);
}

void CActorStrip::SetCardSize(int w, int h, int gap)
{
	m_cardW = (std::max)(10, w);
	m_cardH = (std::max)(10, h);
	m_gap = (std::max)(0, gap);
	m_barH = (std::max)(6, gap + 1);
	SetScroll(m_scroll);
	if (GetSafeHwnd())
		Invalidate(FALSE);
}

void CActorStrip::SetCount(int count)
{
	if (count != m_count)
	{
		m_scroll = 0;
		m_vscroll = 0;
	}
	m_count = (std::max)(0, count);
	if (m_hot >= m_count)
	{
		m_hot = -1;
		m_hotPart = 0;
	}
	m_tipRow = -1;
	SetScroll(m_scroll);
	SetVScroll(m_vscroll);
	if (GetSafeHwnd())
		Invalidate(FALSE);
}

bool CActorStrip::NeedVBar() const
{
	if (!m_wrap || !GetSafeHwnd() || m_count <= 0)
		return false;
	CRect rc;
	GetClientRect(&rc);
	return CalcWrapHeight(rc.Width()) > rc.Height() + 1;
}

int CActorStrip::WrapWidth() const
{
	CRect rc;
	if (GetSafeHwnd()) GetClientRect(&rc);
	return (std::max)(1, rc.Width() - (NeedVBar() ? m_barH + 3 : 0));
}

int CActorStrip::MaxVScroll() const
{
	if (!NeedVBar())
		return 0;
	CRect rc;
	GetClientRect(&rc);
	return (std::max)(0, CalcWrapHeight(WrapWidth()) - rc.Height());
}

void CActorStrip::SetVScroll(int pos)
{
	pos = (std::max)(0, (std::min)(pos, MaxVScroll()));
	if (pos != m_vscroll)
	{
		m_vscroll = pos;
		if (GetSafeHwnd())
			Invalidate(FALSE);
	}
}

bool CActorStrip::VThumbRect(CRect& thumb) const
{
	if (!NeedVBar())
		return false;
	CRect rc;
	GetClientRect(&rc);
	const int content = CalcWrapHeight(WrapWidth());
	if (content <= rc.Height() || rc.Height() <= 0)
		return false;
	const int track = rc.Height();
	const int th = (std::max)(m_barH * 3, track * rc.Height() / content);
	const int maxS = content - rc.Height();
	const int ty = (track - th) * m_vscroll / (std::max)(1, maxS);
	thumb.SetRect(rc.right - m_barH, ty, rc.right, ty + th);
	return true;
}

int CActorStrip::CalcWrapHeight(int width) const
{
	if (m_count <= 0)
		return 0;
	const int rows = (m_count + PerRow(width) - 1) / PerRow(width);
	return rows * m_cardH + (rows - 1) * m_gap;
}

int CActorStrip::ContentWidth() const
{
	if (m_wrap)
		return 0;   // 여러 줄 모드: 가로 스크롤 없음
	return m_count > 0 ? m_count * m_cardW + (m_count - 1) * m_gap : 0;
}

int CActorStrip::MaxScroll() const
{
	if (!GetSafeHwnd())
		return 0;
	CRect rc;
	GetClientRect(&rc);
	return (std::max)(0, ContentWidth() - rc.Width());
}

void CActorStrip::SetScroll(int pos)
{
	pos = (std::max)(0, (std::min)(pos, MaxScroll()));
	if (pos != m_scroll)
	{
		m_scroll = pos;
		if (GetSafeHwnd())
			Invalidate(FALSE);
	}
}

CRect CActorStrip::CardRect(int i) const
{
	if (m_wrap)
	{
		const int per = PerRow(WrapWidth());   // 세로 스크롤바 자리 제외
		const int x = (i % per) * (m_cardW + m_gap);
		const int y = (i / per) * (m_cardH + m_gap) - m_vscroll;
		return CRect(x, y, x + m_cardW, y + m_cardH);
	}
	const int x = i * (m_cardW + m_gap) - m_scroll;
	return CRect(x, 0, x + m_cardW, m_cardH);
}

bool CActorStrip::ThumbRect(CRect& thumb) const
{
	CRect rc;
	GetClientRect(&rc);
	const int content = ContentWidth();
	if (content <= rc.Width() || rc.Width() <= 0)
		return false;
	const int track = rc.Width();
	const int tw = (std::max)(m_barH * 3, track * rc.Width() / content);
	const int maxS = content - rc.Width();
	const int tx = (track - tw) * m_scroll / (std::max)(1, maxS);
	thumb.SetRect(tx, rc.bottom - m_barH, tx + tw, rc.bottom);
	return true;
}

int CActorStrip::HitTest(CPoint pt) const
{
	if (!m_wrap && (pt.y < 0 || pt.y >= m_cardH))
		return -1;
	for (int i = 0; i < m_count; ++i)
	{
		if (CardRect(i).PtInRect(pt))
			return i;
	}
	return -1;
}

int CActorStrip::PartAt(int i, CPoint pt) const
{
	if (i < 0 || !m_onHitPart)
		return 0;
	return m_onHitPart(i, CardRect(i), pt);
}

void CActorStrip::OnPaint()
{
	CPaintDC paint(this);
	CRect rc;
	GetClientRect(&rc);

	CDC mem;
	mem.CreateCompatibleDC(&paint);
	CBitmap bmp;
	bmp.CreateCompatibleBitmap(&paint, (std::max)(1, rc.Width()), (std::max)(1, rc.Height()));
	CBitmap* oldBmp = mem.SelectObject(&bmp);
	mem.FillSolidRect(rc, m_back);

	if (m_count == 0)
	{
		if (!m_empty.IsEmpty())
		{
			CFont* old = mem.SelectObject(GetParent()->GetFont());
			mem.SetBkMode(TRANSPARENT);
			mem.SetTextColor(m_text);
			CRect tr(0, 0, rc.right, m_cardH);
			TextFB::DrawFmt(&mem, m_empty, tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
			mem.SelectObject(old);
		}
	}
	else if (m_onDraw)
	{
		for (int i = 0; i < m_count; ++i)
		{
			const CRect card = CardRect(i);
			if (card.right < 0 || card.left > rc.right || card.bottom < 0 || card.top > rc.bottom)
				continue;
			m_onDraw(&mem, i, card, i == m_hot);
		}
	}

	CRect vthumb;
	if (VThumbRect(vthumb))
	{
		// 여러 줄 모드: 오른쪽 세로 스크롤바
		mem.FillSolidRect(CRect(rc.right - m_barH, 0, rc.right, rc.bottom), m_bar);
		vthumb.DeflateRect(1, 0);
		CBrush br(m_thumb);
		CPen pen(PS_SOLID, 1, m_thumb);
		CBrush* ob = mem.SelectObject(&br);
		CPen* op = mem.SelectObject(&pen);
		mem.RoundRect(vthumb, CPoint(vthumb.Width(), vthumb.Width()));
		mem.SelectObject(ob);
		mem.SelectObject(op);
	}

	CRect thumb;
	if (ThumbRect(thumb))
	{
		mem.FillSolidRect(CRect(0, rc.bottom - m_barH, rc.right, rc.bottom), m_bar);
		thumb.DeflateRect(0, 1);
		CBrush br(m_thumb);
		CPen pen(PS_SOLID, 1, m_thumb);
		CBrush* ob = mem.SelectObject(&br);
		CPen* op = mem.SelectObject(&pen);
		mem.RoundRect(thumb, CPoint(thumb.Height(), thumb.Height()));
		mem.SelectObject(ob);
		mem.SelectObject(op);
	}

	paint.BitBlt(0, 0, rc.Width(), rc.Height(), &mem, 0, 0, SRCCOPY);
	mem.SelectObject(oldBmp);
}

void CActorStrip::OnSize(UINT nType, int cx, int cy)
{
	CWnd::OnSize(nType, cx, cy);
	SetScroll(m_scroll);
	SetVScroll(m_vscroll);
	Invalidate(FALSE);
}

BOOL CActorStrip::OnMouseWheel(UINT, short zDelta, CPoint)
{
	if (m_wrap)
	{
		// 여러 줄 모드: 휠 한 칸 = 카드 한 줄
		if (MaxVScroll() <= 0)
			return FALSE;
		SetVScroll(m_vscroll - zDelta * (m_cardH + m_gap) / WHEEL_DELTA);
		return TRUE;
	}
	if (MaxScroll() <= 0)
		return FALSE;
	SetScroll(m_scroll - zDelta * (m_cardW + m_gap) / WHEEL_DELTA);
	return TRUE;
}

void CActorStrip::OnMouseHWheel(UINT, short zDelta, CPoint)
{
	SetScroll(m_scroll + zDelta * (m_cardW + m_gap) / WHEEL_DELTA);
}

void CActorStrip::OnMouseMove(UINT nFlags, CPoint pt)
{
	if (m_dragVBar)
	{
		CRect rc, thumb;
		GetClientRect(&rc);
		if (VThumbRect(thumb))
		{
			const int track = rc.Height() - thumb.Height();
			if (track > 0)
				SetVScroll(m_dragStartVScroll + (pt.y - m_dragStartY) * MaxVScroll() / track);
		}
		return;
	}
	if (m_dragBar)
	{
		CRect rc, thumb;
		GetClientRect(&rc);
		if (ThumbRect(thumb))
		{
			const int track = rc.Width() - thumb.Width();
			if (track > 0)
				SetScroll(m_dragStartScroll + (pt.x - m_dragStartX) * MaxScroll() / track);
		}
		return;
	}
	if (!m_tracking)
	{
		TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, m_hWnd, 0 };
		m_tracking = ::TrackMouseEvent(&tme) != FALSE;
	}
	const int hot = HitTest(pt);
	const int part = PartAt(hot, pt);
	if (hot != m_hot || part != m_hotPart)
	{
		m_hot = hot;
		m_hotPart = part;
		Invalidate(FALSE);
	}
	if (m_tip.GetSafeHwnd() && hot != m_tipRow)
	{
		m_tipRow = hot;
		const CString text = (hot >= 0 && m_onTip) ? m_onTip(hot) : CString();
		m_tip.UpdateTipText(text.IsEmpty() ? L"" : static_cast<LPCWSTR>(text), this);
		if (text.IsEmpty())
			m_tip.Pop();
	}
	CWnd::OnMouseMove(nFlags, pt);
}

LRESULT CActorStrip::OnMouseLeave(WPARAM, LPARAM)
{
	m_tracking = false;
	m_tipRow = -1;
	if (m_hot >= 0)
	{
		m_hot = -1;
		m_hotPart = 0;
		Invalidate(FALSE);
	}
	return 0;
}

void CActorStrip::OnLButtonDown(UINT nFlags, CPoint pt)
{
	CRect rc, thumb;
	GetClientRect(&rc);
	if (VThumbRect(thumb) && pt.x >= rc.right - m_barH)
	{
		// 세로 스크롤바: 끌기 / 트랙 클릭 (한 화면씩)
		if (pt.y >= thumb.top && pt.y < thumb.bottom)
		{
			m_dragVBar = true;
			m_dragStartY = pt.y;
			m_dragStartVScroll = m_vscroll;
			SetCapture();
		}
		else
			SetVScroll(m_vscroll + (pt.y < thumb.top ? -rc.Height() : rc.Height()));
		return;
	}
	if (ThumbRect(thumb) && pt.y >= rc.bottom - m_barH)
	{
		if (thumb.PtInRect(pt) || (pt.x >= thumb.left && pt.x < thumb.right))
		{
			m_dragBar = true;
			m_dragStartX = pt.x;
			m_dragStartScroll = m_scroll;
			SetCapture();
		}
		else
		{
			// 트랙 클릭: 한 화면씩 이동
			SetScroll(m_scroll + (pt.x < thumb.left ? -rc.Width() : rc.Width()));
		}
		return;
	}
	// 카드 위 버튼 (즐겨찾기 하트 등)
	const int i = HitTest(pt);
	const int part = PartAt(i, pt);
	if (part > 0 && m_onPartClick)
	{
		m_onPartClick(i, part);
		return;
	}
	CWnd::OnLButtonDown(nFlags, pt);
}

void CActorStrip::OnLButtonUp(UINT nFlags, CPoint pt)
{
	if (m_dragBar || m_dragVBar)
	{
		m_dragBar = false;
		m_dragVBar = false;
		ReleaseCapture();
	}
	CWnd::OnLButtonUp(nFlags, pt);
}

void CActorStrip::OnCaptureChanged(CWnd* pWnd)
{
	m_dragBar = false;
	m_dragVBar = false;
	CWnd::OnCaptureChanged(pWnd);
}

void CActorStrip::OnLButtonDblClk(UINT nFlags, CPoint pt)
{
	const int i = HitTest(pt);
	const int part = PartAt(i, pt);
	if (part > 0 && m_onPartClick)
	{
		m_onPartClick(i, part);   // 버튼을 빠르게 두 번 누름 = 두 번 클릭 (더블클릭 동작 안 함)
		return;
	}
	if (i >= 0 && m_onActivate)
	{
		m_onActivate(i);
		return;
	}
	CWnd::OnLButtonDblClk(nFlags, pt);
}

BOOL CActorStrip::PreTranslateMessage(MSG* pMsg)
{
	if (m_tip.GetSafeHwnd())
		m_tip.RelayEvent(pMsg);
	return CWnd::PreTranslateMessage(pMsg);
}

// ---------------------------------------------------------------------------
// CCardPopup

BEGIN_MESSAGE_MAP(CCardPopup, CWnd)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_NCHITTEST()
	ON_WM_MOUSEACTIVATE()
	ON_WM_MOUSEMOVE()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_RBUTTONUP()
	ON_WM_MOUSEWHEEL()
	ON_WM_TIMER()
END_MESSAGE_MAP()

bool CCardPopup::CreatePopup(CWnd* owner)
{
	const CString cls = AfxRegisterWndClass(CS_DROPSHADOW | CS_DBLCLKS, ::LoadCursor(nullptr, IDC_ARROW), nullptr);   // 더블클릭 (m_interactive 팝업)
	return CreateEx(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, cls, L"", WS_POPUP,
		CRect(0, 0, 10, 10), owner, 0) != FALSE;
}

void CCardPopup::ShowNear(const CRect& anchor, CSize size, bool preferBelow)
{
	if (!GetSafeHwnd())
		return;
	// 모니터 작업 영역 안에서: 기준 영역 위쪽(가운데 정렬), 공간이 없으면 아래쪽
	MONITORINFO mi = { sizeof(mi) };
	CRect work(0, 0, ::GetSystemMetrics(SM_CXSCREEN), ::GetSystemMetrics(SM_CYSCREEN));
	if (::GetMonitorInfoW(::MonitorFromRect(&anchor, MONITOR_DEFAULTTONEAREST), &mi))
		work = mi.rcWork;
	const int gap = 6;
	int x = anchor.left + (anchor.Width() - size.cx) / 2;
	int y = anchor.top - gap - size.cy;
	if (preferBelow)
	{
		y = anchor.bottom + gap;
		if (y + size.cy > work.bottom)
			y = anchor.top - gap - size.cy;   // 아래 공간이 없으면 위
	}
	else if (y < work.top)
		y = anchor.bottom + gap;
	const int cw = static_cast<int>(size.cx), ch = static_cast<int>(size.cy);   // LONG → int (std::min / max 형 맞춤)
	x = (std::max)(static_cast<int>(work.left), (std::min)(x, static_cast<int>(work.right) - cw));
	y = (std::max)(static_cast<int>(work.top), (std::min)(y, static_cast<int>(work.bottom) - ch));
	PlaceAndShow(x, y, cw, ch);
}

void CCardPopup::ShowCentered(const CRect& anchor, CSize size)
{
	if (!GetSafeHwnd())
		return;
	MONITORINFO mi = { sizeof(mi) };
	CRect work(0, 0, ::GetSystemMetrics(SM_CXSCREEN), ::GetSystemMetrics(SM_CYSCREEN));
	if (::GetMonitorInfoW(::MonitorFromRect(&anchor, MONITOR_DEFAULTTONEAREST), &mi))
		work = mi.rcWork;
	const int cw = static_cast<int>(size.cx), ch = static_cast<int>(size.cy);
	int x = anchor.CenterPoint().x - cw / 2;
	int y = anchor.CenterPoint().y - ch / 2;
	x = (std::max)(static_cast<int>(work.left), (std::min)(x, static_cast<int>(work.right) - cw));
	y = (std::max)(static_cast<int>(work.top), (std::min)(y, static_cast<int>(work.bottom) - ch));
	PlaceAndShow(x, y, cw, ch);
}

namespace
{
	double PopupNowMs()
	{
		static LARGE_INTEGER freq = {};
		if (!freq.QuadPart)
			::QueryPerformanceFrequency(&freq);
		LARGE_INTEGER now = {};
		::QueryPerformanceCounter(&now);
		return static_cast<double>(now.QuadPart) * 1000.0 / static_cast<double>(freq.QuadPart ? freq.QuadPart : 1);
	}
}

void CCardPopup::UpdateShadow(const CRect& pr, BYTE alpha)
{
	if (!m_softShadow || pr.IsRectEmpty() || !GetSafeHwnd())
		return;
	HDC screen = ::GetDC(nullptr);
	const int dpi = (std::max)(96, ::GetDeviceCaps(screen, LOGPIXELSY));
	const int R = ::MulDiv(18, dpi, 96);      // 그림자 번짐 폭
	const int offY = ::MulDiv(4, dpi, 96);    // 아래로 내림
	const int corner = ::MulDiv(6, dpi, 96);  // 모서리 둥글기
	const int W = pr.Width() + R * 2, H = pr.Height() + R * 2;
	if (!m_shadow.GetSafeHwnd())
	{
		const CString cls = AfxRegisterWndClass(0, ::LoadCursor(nullptr, IDC_ARROW), nullptr, nullptr);
		CWnd* owner = GetOwner();
		m_shadow.CreateEx(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TOPMOST, cls, L"", WS_POPUP,
			CRect(0, 0, 1, 1), owner, 0);
	}
	if (!m_shadow.GetSafeHwnd())
	{
		::ReleaseDC(nullptr, screen);
		return;
	}
	if (!m_shadowBmp || m_shadowSize != CSize(W, H))
	{
		if (m_shadowBmp)
			::DeleteObject(m_shadowBmp);
		BITMAPINFO bi = {};
		bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
		bi.bmiHeader.biWidth = W;
		bi.bmiHeader.biHeight = -H;
		bi.bmiHeader.biPlanes = 1;
		bi.bmiHeader.biBitCount = 32;
		bi.bmiHeader.biCompression = BI_RGB;
		void* bits = nullptr;
		m_shadowBmp = ::CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
		m_shadowSize = CSize(W, H);
		if (!m_shadowBmp || !bits)
		{
			if (m_shadowBmp)
				::DeleteObject(m_shadowBmp);
			m_shadowBmp = nullptr;
			::ReleaseDC(nullptr, screen);
			return;
		}
		// 팝업 자리(둥근 사각형)에서 바깥으로 멀어질수록 흐려짐 - 검정이라 색은 0, 알파만
		DWORD* px = static_cast<DWORD*>(bits);
		const double maxA = 170.0;
		const int l = R, t = R, r = R + pr.Width(), b = R + pr.Height();
		for (int y = 0; y < H; ++y)
		{
			for (int x = 0; x < W; ++x)
			{
				// 둥근 사각형까지 거리
				const int cx = (std::max)(l + corner, (std::min)(x, r - corner));
				const int cy = (std::max)(t + corner, (std::min)(y, b - corner));
				const double dx = x - cx, dy = y - cy;
				const double d = std::sqrt(dx * dx + dy * dy) - corner;
				double a = 0.0;
				if (d <= 0.0)
					a = maxA;
				else if (d < R)
				{
					const double f = 1.0 - d / R;
					a = maxA * f * f;
				}
				px[static_cast<size_t>(y) * W + x] = static_cast<DWORD>(static_cast<BYTE>(a + 0.5)) << 24;
			}
		}
	}
	HDC mem = ::CreateCompatibleDC(screen);
	HGDIOBJ old = ::SelectObject(mem, m_shadowBmp);
	POINT pos = { pr.left - R, pr.top - R + offY };
	SIZE sz = { W, H };
	POINT sp = { 0, 0 };
	BLENDFUNCTION bf = { AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA };
	::UpdateLayeredWindow(m_shadow.GetSafeHwnd(), screen, &pos, &sz, mem, &sp, 0, &bf, ULW_ALPHA);
	::SelectObject(mem, old);
	::DeleteDC(mem);
	::ReleaseDC(nullptr, screen);
	// 팝업 바로 아래에 (팝업보다 위로 오지 않게)
	m_shadow.SetWindowPos(this, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void CCardPopup::HideShadow()
{
	if (m_shadow.GetSafeHwnd() && m_shadow.IsWindowVisible())
		m_shadow.ShowWindow(SW_HIDE);
}

void CCardPopup::GrowFrame(double e, BYTE alpha)
{
	// 가운데 · 크기를 실수로 보간 → 크기 먼저 반올림, 자리는 가운데에서 (좌우 · 위아래를 따로 반올림하면 1px 씩 흔들림)
	const CRect& a = m_growStart;
	const CRect& b = m_growTo;
	const double acx = (a.left + a.right) / 2.0, acy = (a.top + a.bottom) / 2.0;
	const double bcx = (b.left + b.right) / 2.0, bcy = (b.top + b.bottom) / 2.0;
	const double w = a.Width() + (b.Width() - a.Width()) * e;
	const double h = a.Height() + (b.Height() - a.Height()) * e;
	const double cxp = acx + (bcx - acx) * e, cyp = acy + (bcy - acy) * e;
	const int W = (std::max)(1, static_cast<int>(w + 0.5)), H = (std::max)(1, static_cast<int>(h + 0.5));
	const int L = static_cast<int>(std::floor(cxp - W / 2.0 + 0.5)), T = static_cast<int>(std::floor(cyp - H / 2.0 + 0.5));

	HDC screen = ::GetDC(nullptr);
	HDC mem = ::CreateCompatibleDC(screen);
	HBITMAP bmp = ::CreateCompatibleBitmap(screen, W, H);
	HGDIOBJ oldBmp = ::SelectObject(mem, bmp);
	{
		HDC src = ::CreateCompatibleDC(screen);
		HGDIOBJ os = ::SelectObject(src, m_growBmp.GetSafeHandle());
		::SetStretchBltMode(mem, HALFTONE);
		::SetBrushOrgEx(mem, 0, 0, nullptr);
		::StretchBlt(mem, 0, 0, W, H, src, 0, 0, m_growBmpSize.cx, m_growBmpSize.cy, SRCCOPY);
		::SelectObject(src, os);
		::DeleteDC(src);
	}
	POINT pos = { L, T };
	SIZE sz = { W, H };
	POINT sp = { 0, 0 };
	BLENDFUNCTION bf = { AC_SRC_OVER, 0, alpha, 0 };   // 그림 전체를 같은 투명도로
	::UpdateLayeredWindow(GetSafeHwnd(), screen, &pos, &sz, mem, &sp, 0, &bf, ULW_ALPHA);
	::SelectObject(mem, oldBmp);
	::DeleteObject(bmp);
	::DeleteDC(mem);
	::ReleaseDC(nullptr, screen);
	UpdateShadow(CRect(L, T, L + W, T + H), alpha);   // 그림자도 같은 자리 · 투명도로
}

void CCardPopup::PlaceAndShow(int x, int y, int cx, int cy)
{
	const bool wasHidden = !IsWindowVisible();
	if (wasHidden && m_fadeMs > 0 && !m_growFrom.IsRectEmpty())
	{
		// 커지며 나타나기: 끝 크기로 한 번 그려 두고, 기준 자리에서 시작 - 장면마다 자리 · 크기 · 그림 · 투명도를 한 번에 (UpdateLayeredWindow)
		//  계층 창 방식을 새로 (예전 SetLayeredWindowAttributes 상태를 지움)
		if (GetExStyle() & WS_EX_LAYERED)
			ModifyStyleEx(WS_EX_LAYERED, 0);
		ModifyStyleEx(0, WS_EX_LAYERED);
		m_growTo.SetRect(x, y, x + cx, y + cy);
		m_growStart = m_growFrom;
		m_growFrom.SetRectEmpty();   // 한 번만
		m_growBmp.DeleteObject();
		m_growBmpSize = CSize(cx, cy);
		{
			CClientDC cdc(this);
			CDC mem;
			mem.CreateCompatibleDC(&cdc);
			m_growBmp.CreateCompatibleBitmap(&cdc, (std::max)(1, cx), (std::max)(1, cy));
			CBitmap* old = mem.SelectObject(&m_growBmp);
			const CRect full(0, 0, cx, cy);
			mem.FillSolidRect(full, m_back);
			if (m_onDraw)
				m_onDraw(&mem, full);
			mem.SelectObject(old);
		}
		m_growing = true;
		m_fading = true;
		m_fadeStart = ::GetTickCount64();
		m_growT0 = PopupNowMs();
		GrowFrame(0.0, 0);
		SetWindowPos(&CWnd::wndTopMost, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
		SetTimer(kFadeTimer, 10, nullptr);
		return;
	}
	if (wasHidden && m_fadeMs > 0)
	{
		// 투명하게 보인 뒤 타이머로 조금씩 불투명하게 (계층 창 - 끝나면 계층을 풀어 보통 창으로)
		if (!(GetExStyle() & WS_EX_LAYERED))
			ModifyStyleEx(0, WS_EX_LAYERED);
		::SetLayeredWindowAttributes(GetSafeHwnd(), 0, 0, LWA_ALPHA);
		m_fading = true;
		m_fadeStart = ::GetTickCount64();
		SetTimer(kFadeTimer, 15, nullptr);
	}
	m_growing = false;
	m_growFrom.SetRectEmpty();
	SetWindowPos(&CWnd::wndTopMost, x, y, cx, cy, SWP_NOACTIVATE | SWP_SHOWWINDOW);
	UpdateShadow(CRect(x, y, x + cx, y + cy), 255);
	Invalidate(FALSE);
	if (m_fading)
		UpdateWindow();   // 첫 그림을 먼저 (투명한 동안 빈 창이 비치지 않게)
}

void CCardPopup::EndFade()
{
	KillTimer(kFadeTimer);
	if (m_growing)
	{
		// 커지며 나타나기 끝: 원래 자리 · 크기로 (보통 그리기)
		m_growing = false;
		m_growBmp.DeleteObject();
		if (IsWindowVisible())
		{
			SetWindowPos(nullptr, m_growTo.left, m_growTo.top, m_growTo.Width(), m_growTo.Height(), SWP_NOACTIVATE | SWP_NOZORDER);
			UpdateShadow(m_growTo, 255);
		}
	}
	if (!m_fading)
		return;
	m_fading = false;
	if (GetExStyle() & WS_EX_LAYERED)
	{
		ModifyStyleEx(WS_EX_LAYERED, 0);
		RedrawWindow(nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
	}
	if (m_onShown && IsWindowVisible())
	{
		const auto f = m_onShown;
		f();
	}
}

void CCardPopup::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent != kFadeTimer)
	{
		CWnd::OnTimer(nIDEvent);
		return;
	}
	if (!m_fading || !IsWindowVisible())
	{
		EndFade();
		return;
	}
	if (m_growing)
	{
		// 커지기: 고해상도 시각으로 진행 (타이머 간격이 고르지 않아도 움직임은 고름)
		const double t = (std::min)(1.0, (PopupNowMs() - m_growT0) / (std::max)(1, m_fadeMs));
		const double e = 1.0 - (1.0 - t) * (1.0 - t) * (1.0 - t);   // ease-out
		if (t >= 1.0)
		{
			GrowFrame(1.0, 255);
			EndFade();
			return;
		}
		const double ea = (std::min)(1.0, e * 1.6);   // 투명도는 조금 더 빨리 불투명
		GrowFrame(e, static_cast<BYTE>(ea * 255.0 + 0.5));
		return;
	}
	const double t = (std::min)(1.0, static_cast<double>(::GetTickCount64() - m_fadeStart) / (std::max)(1, m_fadeMs));
	if (t >= 1.0)
	{
		::SetLayeredWindowAttributes(GetSafeHwnd(), 0, 255, LWA_ALPHA);
		EndFade();
		return;
	}
	const double e = 1.0 - (1.0 - t) * (1.0 - t) * (1.0 - t);   // 처음엔 빠르게, 끝에서 천천히 (ease-out)
	::SetLayeredWindowAttributes(GetSafeHwnd(), 0, static_cast<BYTE>(e * 255.0 + 0.5), LWA_ALPHA);
}

void CCardPopup::Hide()
{
	HideShadow();
	if (GetSafeHwnd() && IsWindowVisible())
		ShowWindow(SW_HIDE);
	if (GetSafeHwnd())
		EndFade();
}

void CCardPopup::OnPaint()
{
	CPaintDC paint(this);
	CRect rc;
	GetClientRect(&rc);
	CDC mem;
	mem.CreateCompatibleDC(&paint);
	CBitmap bmp;
	bmp.CreateCompatibleBitmap(&paint, (std::max)(1, rc.Width()), (std::max)(1, rc.Height()));
	CBitmap* old = mem.SelectObject(&bmp);
	if (m_growing && m_growBmp.GetSafeHandle())
	{
		// 커지는 중: 끝 크기로 그려 둔 그림을 지금 크기로 줄여 보임
		CDC src;
		src.CreateCompatibleDC(&paint);
		CBitmap* os = src.SelectObject(&m_growBmp);
		mem.SetStretchBltMode(HALFTONE);
		::SetBrushOrgEx(mem.GetSafeHdc(), 0, 0, nullptr);
		mem.StretchBlt(0, 0, rc.Width(), rc.Height(), &src, 0, 0, m_growBmpSize.cx, m_growBmpSize.cy, SRCCOPY);
		src.SelectObject(os);
	}
	else
	{
		mem.FillSolidRect(rc, m_back);
		if (m_onDraw)
			m_onDraw(&mem, rc);
	}
	paint.BitBlt(0, 0, rc.Width(), rc.Height(), &mem, 0, 0, SRCCOPY);
	mem.SelectObject(old);
}

