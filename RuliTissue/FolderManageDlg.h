#pragma once

// 폴더 관리 창 (CFolderManageDlg) + 안의 폴더 칩 목록 (CFolderChipList)
//  RuliTissueDlgShared.h 를 통해 포함 (포함 파일 · 도우미는 그쪽에서) - 메인 창(RuliTissueDlg*.cpp)에서만 씀

// ---------------------------------------------------------------------------
// 폴더 관리 창: 등록 폴더를 칩 목록으로 (칩마다 폴더 아이콘 · 경로 · [이동식 디스크] 표시 · ×)

class CFolderChipList : public CWnd
{
public:
	struct Item { CString path; CString tag; bool removable = false; bool offline = false; };
	std::function<void(int)> m_onRemove;   // × 클릭
	std::function<void(int)> m_onOpen;     // 칩 더블클릭 (탐색기로 열기)

	BOOL Create(CWnd* parent, const CRect& rc, UINT id)
	{
		const CString cls = AfxRegisterWndClass(CS_DBLCLKS, ::LoadCursor(nullptr, IDC_ARROW), nullptr, nullptr);
		return CWnd::CreateEx(0, cls, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP, rc, parent, id);
	}
	void SetItems(const std::vector<Item>& items) { m_items = items; m_scroll = 0; m_hotX = -1; if (GetSafeHwnd()) Invalidate(FALSE); }

protected:
	std::vector<Item>  m_items;
	std::vector<CRect> m_chips, m_xs;   // 칩 · × 영역 (내용 좌표, 스크롤 전)
	int  m_scroll = 0, m_contentH = 0;
	int  m_hotX = -1, m_hotChip = -1;
	bool m_tracking = false;

	void DoLayout(CDC* dc, int width)
	{
		m_chips.clear();
		m_xs.clear();
		const int lineH = dc->GetTextExtent(L"Ag가").cy;
		// 한 줄에 폴더 하나: 폭 전체를 채운 사각형 칸
		const int chipH = lineH + 14, pad = 8, gap = 4, xW = lineH;
		int y = pad;
		for (size_t i = 0; i < m_items.size(); ++i)
		{
			const CRect chip(pad, y, width - pad, y + chipH);
			m_chips.push_back(chip);
			m_xs.push_back(CRect(chip.right - 10 - xW, chip.top + (chipH - xW) / 2, chip.right - 10, chip.top + (chipH + xW) / 2));
			y += chipH + gap;
		}
		m_contentH = y - gap + pad;
	}
	int HitChip(CPoint pt, bool* onX) const
	{
		pt.y += m_scroll;
		for (size_t i = 0; i < m_chips.size(); ++i)
			if (m_chips[i].PtInRect(pt))
			{
				if (onX) *onX = m_xs[i].PtInRect(pt) != FALSE;
				return static_cast<int>(i);
			}
		return -1;
	}
	afx_msg void OnPaint()
	{
		CPaintDC pdc(this);
		CRect client;
		GetClientRect(&client);
		CDC mem;
		mem.CreateCompatibleDC(&pdc);
		CBitmap bmp;
		bmp.CreateCompatibleBitmap(&pdc, (std::max)(1, client.Width()), (std::max)(1, client.Height()));
		CBitmap* oldBmp = mem.SelectObject(&bmp);
		mem.FillSolidRect(&client, TCOL(TC_EDIT));
		{
			CBrush border(TCOL(TC_BORDER));
			mem.FrameRect(&client, &border);
		}
		CFont* oldFont = mem.SelectObject(GetParent()->GetFont());
		mem.SetBkMode(TRANSPARENT);
		DoLayout(&mem, client.Width());
		m_scroll = (std::max)(0, (std::min)(m_scroll, m_contentH - client.Height()));
		if (m_items.empty())
		{
			mem.SetTextColor(TCOL(TC_SUB2));
			TextFB::DrawFmt(&mem, L"등록된 폴더가 없습니다.\n[폴더 추가...] 로 동영상 폴더를 등록하세요.", &client, DT_CENTER | DT_VCENTER | DT_WORDBREAK | DT_NOPREFIX);
		}
		const int lineH = mem.GetTextExtent(L"Ag가").cy;
		for (size_t i = 0; i < m_items.size() && i < m_chips.size(); ++i)
		{
			CRect chip = m_chips[i];
			chip.OffsetRect(0, -m_scroll);
			if (chip.bottom < 0 || chip.top > client.bottom)
				continue;
			const Item& it = m_items[i];
			const COLORREF back = it.removable ? TCOL(TC_LABELCARD) : TCOL(TC_COMBO);   // 이동식 디스크 = 보라빛
			mem.FillSolidRect(&chip, back);   // 꽉 찬 사각형 칸
			if (static_cast<int>(i) == m_hotChip)
			{
				CBrush hot(TCOL(TC_CARDHOT));
				mem.FrameRect(&chip, &hot);   // 마우스 오버 테두리
			}
			const COLORREF text = it.offline ? TCOL(TC_SUB2) : TCOL(TC_TEXT);
			// 종류별 아이콘: 이동식 디스크 = USB, 찾을 수 없음 = 폴더 + !, 일반 = 폴더 + 재생
			{
				const int isz = lineH + 4;
				const int iy = chip.top + (chip.Height() - isz) / 2;
				CRect icon(chip.left + 10, iy, chip.left + 10 + isz, iy + isz);
				if (it.removable)    VectorIcon::UsbDrive(&mem, icon, text, 1.0);
				else if (it.offline) VectorIcon::FolderWarn(&mem, icon, text, 1.0);
				else                 VectorIcon::FolderPlay(&mem, icon, text, 1.0);
			}
			int x = chip.left + 10 + lineH + 4 + 10;
			CRect xr = m_xs[i];
			xr.OffsetRect(0, -m_scroll);
			const int tagW = it.tag.IsEmpty() ? 0 : TextFB::Width(&mem, it.tag) + 8;
			mem.SetTextColor(text);
			TextFB::Draw(&mem, it.path, CRect(x, chip.top, xr.left - 8 - tagW, chip.bottom), DT_LEFT, true);
			if (!it.tag.IsEmpty())
			{
				mem.SetTextColor(it.offline ? RGB(0xF2, 0x9B, 0x54) : TCOL(TC_SUB2));
				TextFB::Draw(&mem, it.tag, CRect(xr.left - 8 - tagW + 8, chip.top, xr.left - 8, chip.bottom), DT_LEFT, true);
			}
			// × (마우스를 올리면 빨강)
			const COLORREF xc = (static_cast<int>(i) == m_hotX) ? RGB(0xDB, 0x37, 0x37) : TCOL(TC_SUB2);
			CPen xp(PS_SOLID, 2, xc);
			CPen* op = mem.SelectObject(&xp);
			const int m = xr.Width() / 4;
			mem.MoveTo(xr.left + m, xr.top + m);
			mem.LineTo(xr.right - m, xr.bottom - m);
			mem.MoveTo(xr.right - m, xr.top + m);
			mem.LineTo(xr.left + m, xr.bottom - m);
			mem.SelectObject(op);
		}
		mem.SelectObject(oldFont);
		pdc.BitBlt(0, 0, client.Width(), client.Height(), &mem, 0, 0, SRCCOPY);
		mem.SelectObject(oldBmp);
	}
	afx_msg BOOL OnEraseBkgnd(CDC*) { return TRUE; }
	afx_msg void OnLButtonDown(UINT, CPoint pt)
	{
		SetFocus();
		bool onX = false;
		const int i = HitChip(pt, &onX);
		if (i >= 0 && onX && m_onRemove)
			m_onRemove(i);
	}
	afx_msg void OnLButtonDblClk(UINT, CPoint pt)
	{
		bool onX = false;
		const int i = HitChip(pt, &onX);
		if (i >= 0 && !onX && m_onOpen)
			m_onOpen(i);
	}
	afx_msg void OnMouseMove(UINT, CPoint pt)
	{
		if (!m_tracking)
		{
			TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, m_hWnd, 0 };
			m_tracking = ::TrackMouseEvent(&tme) != FALSE;
		}
		bool onX = false;
		const int i = HitChip(pt, &onX);
		const int hx = onX ? i : -1;
		if (hx != m_hotX || i != m_hotChip)
		{
			m_hotX = hx;
			m_hotChip = i;
			Invalidate(FALSE);
		}
	}
	afx_msg LRESULT OnMouseLeave(WPARAM, LPARAM)
	{
		m_tracking = false;
		m_hotX = m_hotChip = -1;
		Invalidate(FALSE);
		return 0;
	}
	afx_msg BOOL OnMouseWheel(UINT, short zDelta, CPoint)
	{
		m_scroll -= zDelta / 3;
		Invalidate(FALSE);
		return TRUE;
	}
	DECLARE_MESSAGE_MAP()
};

class CFolderManageDlg : public CDialogEx
{
public:
	explicit CFolderManageDlg(CWnd* parent) : CDialogEx(IDD_FOLDER_MANAGE, parent) {}
	std::function<std::vector<CFolderChipList::Item>()> m_getItems;   // 지금 등록 폴더 목록
	std::function<bool()> m_onAdd;                                     // [폴더 추가...] (추가했으면 true)
	std::function<bool(int)> m_onRemove;                               // 칩 × (제거했으면 true)
	std::function<void(int)> m_onOpen;                                 // 칩 더블클릭
	std::function<void()> m_onRefreshState;                            // 연결 상태 다시 확인 (드라이브 문자 변경 · 연결 여부)

protected:
	CFolderChipList  m_chips;
	CDarkDialogTheme m_theme;
	CString m_lastSig;   // 마지막으로 표시한 목록 (경로 · 상태) - 바뀌었을 때만 다시 그림
	void Reload(bool force = true)
	{
		const std::vector<CFolderChipList::Item> items = m_getItems ? m_getItems() : std::vector<CFolderChipList::Item>();
		CString sig;
		for (const CFolderChipList::Item& it : items)
			sig += it.path + L"|" + it.tag + L"\n";
		if (!force && sig == m_lastSig)
			return;   // 상태 그대로 (스크롤 · 마우스 오버 유지)
		m_lastSig = sig;
		m_chips.SetItems(items);
		CString info;
		info.Format(L"등록 폴더 %d개 · 칩의 × = 목록에서 제거 (파일은 그대로), 칩 더블클릭 = 탐색기로 열기", static_cast<int>(items.size()));
		SetDlgItemText(IDC_FM_INFO, info);
	}
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
	{
		if (HBRUSH br = m_theme.CtlColor(pDC, pWnd, nCtlColor))
			return br;
		return CDialogEx::OnCtlColor(pDC, pWnd, nCtlColor);
	}
	afx_msg void OnAdd()
	{
		if (m_onAdd && m_onAdd())
			Reload();
	}
	// 이동식 디스크 연결 상태 실시간 반영: 장치 연결 / 분리 알림 + 2초마다 확인 (알림이 안 오는 장치 대비)
	afx_msg BOOL OnDeviceChange(UINT nEventType, DWORD_PTR dwData)
	{
		if (m_onRefreshState)
			m_onRefreshState();
		Reload(false);
		return CDialogEx::OnDeviceChange(nEventType, dwData);
	}
	afx_msg void OnTimer(UINT_PTR id)
	{
		if (id == 1)
		{
			if (m_onRefreshState)
				m_onRefreshState();
			Reload(false);
			return;
		}
		CDialogEx::OnTimer(id);
	}
	afx_msg void OnDestroy()
	{
		KillTimer(1);
		CDialogEx::OnDestroy();
	}
	DECLARE_MESSAGE_MAP()

	virtual BOOL OnInitDialog()
	{
		CDialogEx::OnInitDialog();
		m_theme.Apply(this);
		CRect rc;
		CWnd* place = GetDlgItem(IDC_FM_LIST);
		place->GetWindowRect(&rc);
		ScreenToClient(&rc);
		place->ShowWindow(SW_HIDE);
		m_chips.Create(this, rc, IDC_FM_LIST + 1000);
		m_chips.m_onRemove = [this](int i)
		{
			if (m_onRemove && m_onRemove(i))
				Reload();
		};
		m_chips.m_onOpen = [this](int i) { if (m_onOpen) m_onOpen(i); };
		Reload();
		SetTimer(1, 2000, nullptr);   // 이동식 디스크 연결 상태 확인
		return TRUE;
	}
};
