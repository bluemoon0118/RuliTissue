#include "pch.h"
#include "RuliTissueDlgShared.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// 메인 창 - 그리기: 영상 · 배우 · 제작사 / 레이블 · 태그 · 컬렉션 카드, 목록(리스트) 칸, 오버레이, 커버 이미지 읽기
//  (CRuliTissueDlg 를 주제별 .cpp 로 나눈 것 - 선언은 RuliTissueDlg.h)

bool CRuliTissueDlg::CatGridOwner::GridDrawCard(CDC* dc, int row, const CRect& card, bool selected, bool focused)
{
	if (dlg->m_mode != MODE_STUDIO && !dlg->TagLikeMode())
		return false;
	dlg->DrawStudioCard(dc, row, card, selected, focused);   // 스튜디오 / 태그 / 컬렉션 카드
	// 왼쪽 위 체크 칸 (배우 카드와 같음): 체크했으면 항상, 아니면 그 자리에 마우스가 있을 때만 빈 칸
	if (dlg->CatChecksEnabled() && row >= 0 && row < static_cast<int>(dlg->m_catRows.size()))
	{
		const CatRow& r = dlg->m_catRows[row];
		if (r.kind == CAT_VALUE || r.kind == CAT_LABEL)
		{
			const bool checked = dlg->IsCatChecked(r.kind, r.value);
			if (checked || (dlg->m_catGrid.HotRow() == row && dlg->m_catGrid.HotPart() == 2))
				DrawCardCheck(dc, dlg->ActorCheckRect(card), checked);
		}
	}
	return true;
}

void CRuliTissueDlg::DrawTagPopupCard(CDC* dc, const CRect& outer, const CString& tag)
{
	// 태그 칩 팝업: 태그 탭 카드와 같은 모양 (꼬리표 아이콘 · 이름 (영어, 일본어) · 구분선 · ▶ 영상 수, 즐겨찾기 하트)
	CRect rc = outer;
	rc.DeflateRect(1, 1);
	const int radius = DX(4);
	{
		CBrush br(kCardBack);
		CPen pen(PS_SOLID, 1, TCOL(TC_BORDER));
		CBrush* ob = dc->SelectObject(&br);
		CPen* op = dc->SelectObject(&pen);
		dc->RoundRect(rc, CPoint(radius, radius));
		dc->SelectObject(ob);
		dc->SelectObject(op);
	}
	const int w = rc.Width();
	const CRect area(rc.left + m_cardPad * 2, rc.top + m_cardPad * 2, rc.right - m_cardPad * 2,
		rc.top + m_cardPad * 2 + (w - m_cardPad * 2) * 9 / 16 - m_cardPad * 2);
	DrawBigTagIcon(dc, area, RGB(255, 255, 255), kCardBack);
	if (IsTagFavorite(tag))
		DrawHeart(dc, ActorHeartRect(rc), RGB(0xF2, 0x5C, 0x54), 255, true);

	CFont* normal = GetFont();
	CFont* oldFont = dc->SelectObject(&m_cardNameFont);
	dc->SetBkMode(TRANSPARENT);
	const int x = rc.left + m_cardPad * 2;
	const int right = rc.right - m_cardPad * 2;
	int y = rc.top + m_cardPad * 2 + (w - m_cardPad * 2) * 9 / 16 + m_cardPad;   // 이름 위 여백 (높이 계산과 같게 - 맨 아래 개수 줄이 영상 카드와 같은 높이)

	// 이름 (굵게) + 회색 " (영어, 일본어)"
	CString name = tag, extra;
	const int ti = m_lib.FindNamed(LIST_TAG, tag);
	if (ti >= 0)
	{
		const NamedInfo& tg = m_lib.tagInfos[ti];
		name = tg.name;
		CString parts = tg.nameEn;
		if (!tg.nameJa.IsEmpty())
			parts += (parts.IsEmpty() ? L"" : L", ") + tg.nameJa;
		if (!parts.IsEmpty())
			extra = L" (" + parts + L")";
	}
	dc->SetTextColor(kTextColor);
	TextFB::Draw(dc, name, CRect(x, y, right, y + m_cardLineB), DT_LEFT, true);
	if (!extra.IsEmpty())
	{
		const int nw = TextFB::Width(dc, name);
		if (x + nw < right)
		{
			dc->SelectObject(normal);
			dc->SetTextColor(kCardSub);
			TextFB::Draw(dc, extra, CRect(x + nw, y, right, y + m_cardLineB), DT_LEFT, true);
		}
	}
	y += m_cardLineB + m_cardPad / 2;

	// 구분선 (영상 · 배우 카드처럼 카드 폭 전체)
	dc->FillSolidRect(rc.left, y, rc.Width(), 1, kCardLine);
	y += 1 + m_cardPad;

	// ▶ 영상 수 (가운데)
	dc->SelectObject(normal);
	int videos = 0;
	{
		std::set<CString> seenWork;   // 분할 영상 합쳐 보기: 묶음 = 1편
		for (const VideoItem& v : m_lib.items)
			for (const CString& t : CVideoLibrary::SplitList(v.tags))
				if (t.CompareNoCase(name) == 0)
				{
					if (CountOnce(seenWork, static_cast<int>(&v - m_lib.items.data())))
						++videos;
					break;
				}
	}
	CString vText;
	vText.Format(L"%d", videos);
	const int iconR = (std::max)(4, m_cardLine * 2 / 5);
	const int gapIcon = DX(3);
	const int total = iconR * 2 + gapIcon + dc->GetTextExtent(vText).cx;
	int sx = rc.left + (rc.Width() - total) / 2;
	const int cy = y + m_cardLine / 2;
	dc->SetTextColor(kTextColor);
	DrawPlayIcon(dc, sx + iconR, cy, iconR, kCardIcon, kCardBack);
	sx += iconR * 2 + gapIcon;
	dc->TextOut(sx, y, vText);
	dc->SelectObject(oldFont);
}

void CRuliTissueDlg::DrawStudioCard(CDC* dc, int row, const CRect& rc, bool selected, bool focused)
{
	// 제작사 탭: 카드 폭에 비례한 글자 · 여백 (SetupActorCards), 태그 · 컬렉션: 기본 값
	const bool scaledCard = (m_mode == MODE_STUDIO && m_scardNameFont.GetSafeHandle() && m_scardTextFont.GetSafeHandle());
	const int cPad = scaledCard ? m_scardPad : m_cardPad;
	const int cLineB = scaledCard ? m_scardLineB : m_cardLineB;
	const int cLine = scaledCard ? m_scardLine : m_cardLine;
	CFont* nameFont = scaledCard ? &m_scardNameFont : &m_cardNameFont;
	CFont* textFont = scaledCard ? &m_scardTextFont : GetFont();
	if (row < 0 || row >= static_cast<int>(m_catRows.size()))
		return;
	const CString name = m_catRows[row].value;
	const bool isLabelCard = (m_catRows[row].kind == CAT_LABEL);
	const int radius = DX(4);
	// 레이블 카드는 배경색을 달리 (제작사 #30404D, 레이블 보라빛 #3E3756), 제작사는 레벨마다 색 (맨 아래 = 기본색)
	const COLORREF cardBack = isLabelCard ? TCOL(TC_LABELCARD) : (m_mode == MODE_STUDIO ? StudioLevelBack(name) : kCardBack);

	// 카드 배경
	{
		CBrush br(cardBack);
		CPen pen(PS_SOLID, 1, cardBack);
		CBrush* ob = dc->SelectObject(&br);
		CPen* op = dc->SelectObject(&pen);
		dc->RoundRect(rc, CPoint(radius, radius));
		dc->SelectObject(ob);
		dc->SelectObject(op);
	}

	// 로고 영역: 이미지가 있으면 비율 유지해서 가운데, 없으면 카메라 아이콘
	const CRect area(rc.left + cPad * 2, rc.top + cPad * 2, rc.right - cPad * 2,
		rc.top + cPad * 2 + m_scardLogoH - cPad * 2);
	const bool isTag = (m_mode == MODE_TAG);
	const bool isCol = (m_mode == MODE_COLLECTION);
	const int n = (isTag || isCol || isLabelCard) ? -1 : m_lib.FindNamed(LIST_STUDIO, name);
	const int ln = isLabelCard ? m_lib.FindLabel(name) : -1;
	Gdiplus::Bitmap* logo = (n >= 0) ? GetStudioLogo(m_lib.studios[n].image)
		: ((ln >= 0) ? GetStudioLogo(m_lib.labelInfos[ln].image) : nullptr);
	if (isTag)
	{
		DrawBigTagIcon(dc, area, RGB(255, 255, 255), cardBack);   // 태그: 흰 꼬리표
		// 즐겨찾기: 오른쪽 위 하트 (지정 = 빨간 하트, 하트 자리에 마우스 오버 = 반투명 회색 하트, 누르면 전환)
		const CRect heart = ActorHeartRect(rc);
		if (IsTagFavorite(name))
			DrawHeart(dc, heart, RGB(0xF2, 0x5C, 0x54), 255, true);
		else if (m_catGrid.HotRow() == row && m_catGrid.HotPart() == 1)
			DrawHeart(dc, heart, RGB(0xC8, 0xCC, 0xD0), 170, true);
	}
	else if (isCol)
	{
		DrawCollectionCover(dc, name, area, cardBack);   // 컬렉션: 대표 영상 커버 (없으면 컬렉션 아이콘)
		const CRect heart = ActorHeartRect(rc);
		if (IsCollectionFavorite(name))
			DrawHeart(dc, heart, RGB(0xF2, 0x5C, 0x54), 255, true);
		else if (m_catGrid.HotRow() == row && m_catGrid.HotPart() == 1)
			DrawHeart(dc, heart, RGB(0xC8, 0xCC, 0xD0), 170, true);
	}
	else if (logo && logo->GetWidth() > 0 && logo->GetHeight() > 0)
	{
		const double lw = logo->GetWidth(), lh = logo->GetHeight();
		const double scale = (std::min)(area.Width() / lw, area.Height() / lh);
		const int w = (std::max)(1, static_cast<int>(lw * scale));
		const int h = (std::max)(1, static_cast<int>(lh * scale));
		Gdiplus::Graphics g(dc->GetSafeHdc());
		g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
		g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
		g.DrawImage(logo, area.left + (area.Width() - w) / 2, area.top + (area.Height() - h) / 2, w, h);
	}
	else
	{
		DrawCameraIcon(dc, area, RGB(255, 255, 255));
	}
	// 하위 제작사: 로고 영역 왼쪽 위에 상위 제작사 이름 (작은 칩 "▲ 상위")
	if (n >= 0 && !m_lib.studios[n].parent.IsEmpty() && m_lib.FindNamed(LIST_STUDIO, m_lib.studios[n].parent) >= 0)
	{
		CFont* of = dc->SelectObject(textFont);
		const CString pt = L"▲ " + m_lib.studios[n].parent;
		TEXTMETRIC tm = {};
		dc->GetTextMetrics(&tm);
		const int padX = DX(4);
		const int cw = (std::min)(static_cast<int>(rc.Width()) - cPad * 2, TextFB::Width(dc, pt) + padX * 2);
		const CRect chip(rc.left + cPad, rc.top + cPad, rc.left + cPad + cw, rc.top + cPad + tm.tmHeight + DX(2));
		CBrush br(TCOL(TC_COMBO));
		CPen pen(PS_SOLID, 1, TCOL(TC_COMBO));
		CBrush* ob = dc->SelectObject(&br);
		CPen* op = dc->SelectObject(&pen);
		dc->RoundRect(chip, CPoint(DX(4), DX(4)));
		dc->SelectObject(ob);
		dc->SelectObject(op);
		dc->SetBkMode(TRANSPARENT);
		dc->SetTextColor(kCardSub);
		TextFB::Draw(dc, pt, CRect(chip.left + padX, chip.top, chip.right - padX, chip.bottom), DT_LEFT, true);
		dc->SelectObject(of);
	}

	CFont* normal = textFont;
	CFont* oldFont = dc->SelectObject(nameFont);
	dc->SetBkMode(TRANSPARENT);
	const int x = rc.left + cPad * 2;
	const int right = rc.right - cPad * 2;
	int y = rc.top + cPad * 2 + m_scardLogoH + cPad;   // 이름 위 여백 (높이 계산 textH 와 같게 - 예전에는 이 여백이 맨 아래로 가서 개수 줄 아래가 영상 카드보다 넓었음)

	// 이름 (굵게, 한 줄) - 서브이름은 카드에 표시하지 않음
	//  태그: "한글 (영어, 일본어)" - 괄호 부분은 회색 보통 글꼴 (있는 것만)
	CString extra;
	if (isTag)
	{
		const int ti = m_lib.FindNamed(LIST_TAG, name);
		if (ti >= 0)
		{
			const NamedInfo& tg = m_lib.tagInfos[ti];
			CString parts = tg.nameEn;
			if (!tg.nameJa.IsEmpty())
				parts += (parts.IsEmpty() ? L"" : L", ") + tg.nameJa;
			if (!parts.IsEmpty())
				extra = L" (" + parts + L")";
		}
	}
	dc->SetTextColor(kTextColor);
	CRect nr(x, y, right, y + cLineB);
	TextFB::Draw(dc, name, nr, DT_LEFT, true);
	if (!extra.IsEmpty())
	{
		const int nw = TextFB::Width(dc, name);
		if (x + nw < right)
		{
			dc->SelectObject(normal);
			dc->SetTextColor(kCardSub);
			TextFB::Draw(dc, extra, CRect(x + nw, y, right, y + cLineB), DT_LEFT, true);
			dc->SelectObject(nameFont);
		}
	}
	y += cLineB + cPad / 2;

	// 구분선 (영상 · 배우 카드처럼 카드 폭 전체)
	dc->FillSolidRect(rc.left, y, rc.Width(), 1, kCardLine);
	y += 1 + cPad;

	// ▶ 영상 수 · 배우 수 (가운데)
	dc->SelectObject(normal);
	const int videos = _wtoi(m_listCat.GetItemText(row, 1));
	CString key = name;
	key.MakeLower();
	const std::map<CString, int>& actorCounts = isLabelCard ? m_labelActorCounts : m_studioActorCounts;
	auto ita = actorCounts.find(key);
	const int actors = (ita != actorCounts.end()) ? ita->second : 0;
	CString vText, aText;
	vText.Format(L"%d", videos);
	aText.Format(L"%d", actors);
	const int iconR = (std::max)(4, cLine * 2 / 5);
	const int gapIcon = DX(3), gapGroup = DX(10);
	int total = iconR * 2 + gapIcon + dc->GetTextExtent(vText).cx;
	if (!isTag && !isCol)   // 태그 · 컬렉션 카드는 영상 수만
		total += gapGroup + iconR * 2 + gapIcon + dc->GetTextExtent(aText).cx;
	int sx = rc.left + (rc.Width() - total) / 2;
	const int cy = y + cLine / 2;
	dc->SetTextColor(kTextColor);
	HotCountBack(dc, m_catGrid, sx, iconR * 2 + gapIcon + dc->GetTextExtent(vText).cx, y, cLine, cPad);   // 마우스 오버 = 배경
	DrawPlayIcon(dc, sx + iconR, cy, iconR, kCardIcon, cardBack);
	sx += iconR * 2 + gapIcon;
	dc->TextOut(sx, y, vText);
	if (!isTag && !isCol)
	{
		sx += dc->GetTextExtent(vText).cx + gapGroup;
		HotCountBack(dc, m_catGrid, sx, iconR * 2 + gapIcon + dc->GetTextExtent(aText).cx, y, cLine, cPad);
		DrawPersonIcon(dc, sx + iconR, cy, iconR, kCardIcon);
		sx += iconR * 2 + gapIcon;
		dc->TextOut(sx, y, aText);
	}

	// 선택 테두리
	if (selected)
	{
		CPen pen(PS_SOLID, 2, focused ? kButtonColor : TCOL(TC_BORDER));
		CPen* op = dc->SelectObject(&pen);
		CBrush* ob = static_cast<CBrush*>(dc->SelectStockObject(NULL_BRUSH));
		CRect sr = rc;
		sr.DeflateRect(1, 1);
		dc->RoundRect(sr, CPoint(radius, radius));
		dc->SelectObject(op);
		dc->SelectObject(ob);
	}
	dc->SelectObject(oldFont);
}

void CRuliTissueDlg::DrawStudioTreeNode(CDC* dc, int row, const CRect& rc, bool selected, bool /*hot*/)
{
	// 제작사 [계층] 노드: 제작사 [격자] 카드 그대로 (로고 · 이름 · 구분선 · ▶ 영상 수 · 배우 수, 레벨 배경색, 상위 칩)
	m_treeCardDraw = true;   // 격자 기준 마우스 오버 표시(개수 칸 배경) 끔 - 트리 좌표와 다름
	DrawStudioCard(dc, row, rc, selected, GetFocus() == &m_studioTree);
	m_treeCardDraw = false;
	// 왼쪽 위 체크 칸 (격자 카드와 같음): 체크했으면 항상, 아니면 그 자리에 마우스가 있을 때만 빈 칸
	if (CatChecksEnabled() && row >= 0 && row < static_cast<int>(m_catRows.size()))
	{
		const CatRow& r = m_catRows[row];
		if (r.kind == CAT_VALUE || r.kind == CAT_LABEL)
		{
			const bool checked = IsCatChecked(r.kind, r.value);
			if (checked || m_studioTree.HotCheckRow() == row)
				DrawCardCheck(dc, ActorCheckRect(rc), checked);
		}
	}
}

void CRuliTissueDlg::DrawLabelStripCard(CDC* dc, int i, const CRect& rc, bool hot)
{
	if (i < 0 || i >= static_cast<int>(m_stripLabels.size()))
		return;
	const int code = m_stripLabels[i];
	const bool studio = (code < 0);   // 레이블의 상위 제작사 카드
	const NamedInfo& lb = studio ? m_lib.studios[-code - 1] : m_lib.labelInfos[code];
	const COLORREF back = studio ? kCardBack : TCOL(TC_LABELCARD);   // 제작사 / 레이블 카드 색 (제작사 탭 격자와 같음)
	const int radius = DX(4);
	{
		CBrush br(back);
		CPen pen(PS_SOLID, 1, hot ? (studio ? TCOL(TC_CARDHOT) : TCOL(TC_LABELHOT)) : back);
		CBrush* ob = dc->SelectObject(&br);
		CPen* op = dc->SelectObject(&pen);
		dc->RoundRect(rc, CPoint(radius, radius));
		dc->SelectObject(ob);
		dc->SelectObject(op);
	}
	const int pad = DX(3);
	const int nameH = DY(11);
	const CRect area(rc.left + pad, rc.top + pad, rc.right - pad, rc.bottom - nameH - pad);
	Gdiplus::Bitmap* logo = GetStudioLogo(lb.image);
	if (logo && logo->GetWidth() > 0 && logo->GetHeight() > 0 && area.Width() > 0 && area.Height() > 0)
	{
		const double lw = logo->GetWidth(), lh = logo->GetHeight();
		const double scale = (std::min)(area.Width() / lw, area.Height() / lh);
		const int w = (std::max)(1, static_cast<int>(lw * scale));
		const int h = (std::max)(1, static_cast<int>(lh * scale));
		Gdiplus::Graphics g(dc->GetSafeHdc());
		g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
		g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
		g.DrawImage(logo, area.left + (area.Width() - w) / 2, area.top + (area.Height() - h) / 2, w, h);
	}
	else
	{
		CRect ic = area;
		ic.DeflateRect(area.Width() / 6, area.Height() / 8);
		DrawCameraIcon(dc, ic, RGB(255, 255, 255));
	}
	CFont* old = dc->SelectObject(GetFont());
	dc->SetBkMode(TRANSPARENT);
	dc->SetTextColor(kTextColor);
	CString cardName = lb.name;
	if (!m_stripForActor && studio)
	{
		// 제작사 탭: 하위 제작사 "└ 이름", 상위 제작사 "▲ 이름"
		const bool child = !m_stripOwner.IsEmpty() && lb.parent.CompareNoCase(m_stripOwner) == 0;
		cardName = (child ? L"└ " : L"▲ ") + lb.name;
	}
	if (m_stripForActor && i < static_cast<int>(m_stripCounts.size()))
	{
		// 배우 상세: 이름 오른쪽에 그 배우의 출연 편수  예) "S1 NO.1 STYLE (12)"
		CString c;
		c.Format(L" (%d)", m_stripCounts[i]);
		cardName += c;
	}
	TextFB::Draw(dc, cardName, CRect(rc.left + pad, rc.bottom - nameH - pad / 2, rc.right - pad, rc.bottom - pad / 2), DT_CENTER, true);
	dc->SelectObject(old);
}

void CRuliTissueDlg::DrawVideoStudioCard(CDC* dc, const CRect& rc, bool hot, bool labelCard)
{
	// 영상 상세의 제작사 카드 / 레이블 카드 (각각 따로 한 줄)
	CString studio;
	if (m_curItem >= 0)
		m_editStudio.GetWindowText(studio);
	studio.Trim();
	const bool label = labelCard;
	const CString labelName = (m_curItem >= 0 && LabelRowShown()) ? m_labelChips.Tags()[0] : CString();
	const bool both = false;
	const CString name = labelCard ? labelName : studio;
	const int radius = DX(4);
	const int pad = DX(3);
	CFont* old = dc->SelectObject(GetFont());
	dc->SetBkMode(TRANSPARENT);
	if (name.IsEmpty())
	{
		// 비어 있음: 점선 "선택..." (더블클릭)
		CBrush br(RGB(0x26, 0x32, 0x3B));
		CPen pen(PS_DOT, 1, (hot && !labelCard) ? TCOL(TC_CARDHOT) : TCOL(TC_BORDER));   // 레이블 카드: 수정 불가 (마우스 오버 강조 없음)
		CBrush* ob = dc->SelectObject(&br);
		CPen* op = dc->SelectObject(&pen);
		dc->RoundRect(rc, CPoint(radius, radius));
		dc->SelectObject(ob);
		dc->SelectObject(op);
		dc->SetTextColor(TCOL(TC_SUB2));
		CRect tr = rc;
		TextFB::DrawFmt(dc, m_curItem >= 0 ? (labelCard ? L"레이블 없음" : L"선택...") : L"", tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		dc->SelectObject(old);
		return;
	}
	// 카드 한 칸: 배경(제작사 남색 / 레이블 보라빛) + [이미지 (높이에 맞춤, 넓은 로고는 높이의 3배 폭까지)] 이름
	auto drawSeg = [&](const CRect& sr, const CString& segName, bool isLabel, int rightReserve)
	{
		const NamedInfo* info = nullptr;
		if (isLabel)
		{
			const int li = m_lib.FindLabel(segName);
			if (li >= 0) info = &m_lib.labelInfos[li];
		}
		else
		{
			const int sn = m_lib.FindNamed(LIST_STUDIO, segName);
			if (sn >= 0) info = &m_lib.studios[sn];
		}
		const COLORREF back = kCardBack;   // 제작사 · 레이블 같은 색 (레이블은 품번 DB 값 - 수정 불가, 마우스 오버 강조 없음)
		{
			CBrush br(back);
			CPen pen(PS_SOLID, 1, (hot && !isLabel) ? TCOL(TC_CARDHOT) : back);
			CBrush* ob = dc->SelectObject(&br);
			CPen* op = dc->SelectObject(&pen);
			dc->RoundRect(sr, CPoint(radius, radius));
			dc->SelectObject(ob);
			dc->SelectObject(op);
		}
		const int ih = (std::max)(4, sr.Height() - pad * 2);
		int x = sr.left + pad * 2;
		Gdiplus::Bitmap* logo = info ? GetStudioLogo(info->image) : (isLabel ? GetStudioLogo(m_lib.LabelImage(segName)) : nullptr);   // 레이블: 품번 DB 의 대표 이미지
		if (logo && logo->GetWidth() > 0 && logo->GetHeight() > 0)
		{
			const double lw = logo->GetWidth(), lh = logo->GetHeight();
			const int maxW = (std::min)(ih * 3, (std::max)(ih, sr.Width() / 2));   // 반쪽 카드에서는 폭의 절반까지
			const double scale = (std::min)(maxW / lw, ih / lh);
			const int w = (std::max)(1, static_cast<int>(lw * scale));
			const int h = (std::max)(1, static_cast<int>(lh * scale));
			Gdiplus::Graphics g(dc->GetSafeHdc());
			g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
			g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
			g.DrawImage(logo, x, sr.top + (sr.Height() - h) / 2, w, h);
			x += w + DX(5);
		}
		else
		{
			const CRect ic(x, sr.top + pad, x + ih * 5 / 4, sr.bottom - pad);
			DrawCameraIcon(dc, ic, RGB(255, 255, 255));
			x = ic.right + DX(5);
		}
		dc->SetTextColor(kTextColor);
		const int right = sr.right - pad - rightReserve;
		if (right > x)
			TextFB::Draw(dc, segName, CRect(x, sr.top, right, sr.bottom), DT_LEFT, true);
	};
	const int xReserve = (hot && !labelCard) ? StudioCardXRect(rc).Width() + pad : 0;   // 레이블 카드는 × 없음 (수정 불가)
	if (both)
	{
		// 왼쪽 = 제작사, 오른쪽 = 레이블 (사이 간격)
		const int gapW = DX(3);
		const int half = (rc.Width() - gapW) / 2;
		drawSeg(CRect(rc.left, rc.top, rc.left + half, rc.bottom), studio, false, 0);
		drawSeg(CRect(rc.right - half, rc.top, rc.right, rc.bottom), labelName, true, xReserve);
	}
	else
		drawSeg(rc, name, label, xReserve);
	// 마우스 오버: 오른쪽 끝 × (비우기) - 제작사 카드만 (레이블은 품번 DB 값이라 비우기 없음)
	if (hot && !labelCard)
	{
		const CRect x = StudioCardXRect(rc);
		CBrush br(TCOL(TC_DARK));
		CPen pen(PS_SOLID, 1, TCOL(TC_DARK));
		CBrush* ob = dc->SelectObject(&br);
		CPen* op = dc->SelectObject(&pen);
		dc->Ellipse(x);
		dc->SelectObject(ob);
		dc->SelectObject(op);
		CPen xp(PS_SOLID, (std::max)(1, x.Width() / 8), RGB(0xE0, 0xE6, 0xEA));
		op = dc->SelectObject(&xp);
		const int d = x.Width() * 3 / 10;
		const CPoint c = x.CenterPoint();
		dc->MoveTo(c.x - d, c.y - d); dc->LineTo(c.x + d + 1, c.y + d + 1);
		dc->MoveTo(c.x + d, c.y - d); dc->LineTo(c.x - d - 1, c.y + d + 1);
		dc->SelectObject(op);
	}
	dc->SelectObject(old);
}

bool CRuliTissueDlg::GridDrawCard(CDC* dc, int g, const CRect& card, bool selected, bool focused)
{
	if (VideoLabelActive())
	{
		DrawLabelRow(dc, g, card, selected, focused);   // [레이블]: 체크 · 품번 · 세로 커버 · 제목 · 출연 배우 · 발매일
		return true;
	}
	if (VideoImageCardActive())
	{
		// 영상 탭 [세로] 격자: 이미지만 (세로 카드용으로 자른 커버), [월 모드]: 16:9 이미지만 (모서리 각지게)
		m_cardImageOnly = true;
		m_coverPortrait = VideoPortraitActive();
		DrawVideoCard(dc, GridRowOf(g), card, selected, focused);
		m_cardImageOnly = false;
		m_coverPortrait = false;
	}
	else
		DrawVideoCard(dc, GridRowOf(g), card, selected, focused);   // 합쳐 보기: 첫 파트로 그림 (순번은 고른 파트)
	// 왼쪽 위 체크 칸 (배우 카드와 같음): 체크했으면 항상, 아니면 그 자리에 마우스가 있을 때만 빈 칸 (연도별 보기는 격자를 쓰지 않음)
	const bool checked = IsVideoCardChecked(g);
	if (checked || (m_grid.HotRow() == g && m_grid.HotPart() == kVideoCheckPart))
		DrawCardCheck(dc, ActorCheckRect(card), checked);
	return true;
}

void CRuliTissueDlg::GridDrawGroupHeader(CDC* dc, int firstCard, const CRect& rc)
{
	if (!VideoLabelActive())
		return;
	auto it = m_labelGroups.find(firstCard);
	if (it == m_labelGroups.end())
		return;
	const LabelGroup& grp = it->second;
	const int saved = dc->SaveDC();
	dc->SetBkMode(TRANSPARENT);
	// 줄 카드와 같은 x (격자 여백 DX(2) - SetupActorCards 의 SetTilePad)
	const CRect card(rc.left + DX(2), rc.top, rc.right - DX(2), rc.bottom);

	// 레이블 대표 이미지: 맨 위 (높이 m_limgH, 비율 유지 · 넓은 로고는 높이의 5배 폭까지)
	int top = rc.top + DX(8);
	if (!grp.image.IsEmpty())
	{
		if (Gdiplus::Bitmap* logo = GetStudioLogo(grp.image))
		{
			if (logo->GetWidth() > 0 && logo->GetHeight() > 0)
			{
				const double lw = logo->GetWidth(), lh = logo->GetHeight();
				const double scale = (std::min)(m_limgH / lh, (m_limgH * 5.0) / lw);
				const int w = (std::max)(1, static_cast<int>(lw * scale));
				const int h = (std::max)(1, static_cast<int>(lh * scale));
				Gdiplus::Graphics g(dc->GetSafeHdc());
				g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
				g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
				g.DrawImage(logo, card.left + DX(8), top + (m_limgH - h) / 2, w, h);
			}
		}
		top += m_limgH + DX(6);
	}
	// 첫 줄: 품번(시리즈)의 레이블 (없으면 영상 레이블 이름, 굵게 크게) + (품번) 강조색 + 품번의 설명 + 오른쪽 끝 영상 수
	CRect line(card.left + DX(8), top, card.right - DX(8), top + m_videoLineB);
	{
		CString cnt;
		cnt.Format(L"%d편", grp.count);
		dc->SelectObject(GetFont());
		dc->SetTextColor(TCOL(TC_SUB));
		CRect cr = line;
		TextFB::DrawFmt(dc, cnt, cr, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		line.right -= dc->GetTextExtent(cnt).cx + DX(10);   // 아래 글자가 영상 수와 겹치지 않게
	}
	dc->SelectObject(&m_videoTitleFont);
	dc->SetTextColor(TCOL(TC_TEXT));
	const CString name = !grp.seriesLabel.IsEmpty() ? grp.seriesLabel : (grp.label.IsEmpty() ? CString(L"(레이블 없음)") : grp.label);
	CRect nr = line;
	TextFB::DrawFmt(dc, name, nr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
	int x = line.left + (std::min)(static_cast<int>(line.Width()), static_cast<int>(dc->GetTextExtent(name).cx));
	if (!grp.code.IsEmpty())
	{
		const CString code = L"  (" + grp.code + L")";
		dc->SetTextColor(TCOL(TC_ACCENTTEXT));
		CRect cr(x, line.top, line.right, line.bottom);
		TextFB::DrawFmt(dc, code, cr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
		x += dc->GetTextExtent(code).cx;
	}
	if (!grp.desc.IsEmpty() && x < line.right)
	{
		// 품번(시리즈)의 설명: 라벨 오른쪽 (넘치면 …)
		dc->SelectObject(&m_listFont);
		dc->SetTextColor(TCOL(TC_GRIDSUB));
		CRect cr(x + DX(12), line.top, line.right, line.bottom);
		TextFB::DrawFmt(dc, grp.desc, cr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
	}

	// 아래 구분선 (열 이름 줄은 없앰 - 공간 절약, 2열 배치)
	CPen pen(PS_SOLID, 1, TCOL(TC_EDGE));
	CPen* op = dc->SelectObject(&pen);
	dc->MoveTo(card.left, rc.bottom - DX(2));
	dc->LineTo(card.right, rc.bottom - DX(2));
	dc->SelectObject(op);
	dc->RestoreDC(saved);
}

void CRuliTissueDlg::DrawLabelRow(CDC* dc, int g, const CRect& card, bool selected, bool focused)
{
	const int row = GridRowOf(g);
	if (row < 0 || row >= static_cast<int>(m_view.size()))
		return;
	const int idx = m_view[row];
	const VideoItem& v = m_lib.items[idx];
	const bool hot = (m_grid.HotRow() == g);
	const int radius = DX(4);
	const int saved = dc->SaveDC();
	dc->SetBkMode(TRANSPARENT);

	// 줄 배경: 선택 = 선택색, 마우스 오버 = 조금 밝게, 그 밖 = 카드색
	COLORREF back = kCardBack;
	if (selected)
		back = focused ? TCOL(TC_SEL) : TCOL(TC_SELNOFOCUS);
	else if (hot)
		back = RGB((std::min)(255, GetRValue(kCardBack) + 12), (std::min)(255, GetGValue(kCardBack) + 12), (std::min)(255, GetBValue(kCardBack) + 12));
	{
		CBrush br(back);
		CPen pen(PS_SOLID, 1, selected && focused ? kButtonColor : back);
		CBrush* ob = dc->SelectObject(&br);
		CPen* op = dc->SelectObject(&pen);
		dc->RoundRect(card, CPoint(radius, radius));
		dc->SelectObject(ob);
		dc->SelectObject(op);
	}
	const LabelCols cols = LabelColumns(card);

	// 체크 칸 (늘 보임)
	DrawCardCheck(dc, cols.check, IsVideoCardChecked(g));

	// 텍스트 칸 그리기: 세로 가운데 (여러 줄은 칸 높이까지, 넘치면 …)
	auto drawBlock = [dc](const CString& s, CRect r, UINT fmt)
	{
		if (s.IsEmpty() || r.IsRectEmpty())
			return;
		CRect calc(r.left, 0, r.right, 0);
		TextFB::DrawFmt(dc, s, calc, fmt | DT_CALCRECT);
		const int h = (std::min)(static_cast<int>(calc.Height()), static_cast<int>(r.Height()));
		r.top += (r.Height() - h) / 2;
		r.bottom = r.top + h;
		TextFB::DrawFmt(dc, s, r, fmt);
	};

	// 품번 (굵게) + 분할 영상 순번 / 파트 수
	{
		CString code = v.code;
		code.Trim();
		if (code.IsEmpty())
			code = L"-";
		CString part;
		auto pit = m_gridParts.find(g);
		if (pit != m_gridParts.end() && pit->second.size() > 1)
			part.Format(L"(%d파트)", static_cast<int>(pit->second.size()));
		else
			part = ListPartLabel(idx);
		// 정보 칸 첫 줄: 품번 (굵게) + 오른쪽에 순번 / 파트 수 (회색)
		dc->SelectObject(&m_lblCodeFont);
		dc->SetTextColor(TCOL(TC_TEXT));
		CRect cr = cols.code;
		TextFB::DrawFmt(dc, code, cr, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
		if (!part.IsEmpty())
		{
			const int cw = dc->GetTextExtent(code).cx;
			dc->SelectObject(&m_lblFont);
			dc->SetTextColor(TCOL(TC_SUB));
			CRect pr(cols.code.left + cw + DX(4), cols.code.top, cols.code.right, cols.code.bottom);
			if (pr.left < pr.right)
				TextFB::DrawFmt(dc, part, pr, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
		}
	}

	// 세로 커버 ([패키지] 카드와 같은 세로로 자른 커버, 이미지만)
	{
		const bool oldOnly = m_cardImageOnly, oldPortrait = m_coverPortrait;
		m_cardImageOnly = true;
		m_coverPortrait = true;
		DrawVideoCard(dc, row, cols.cover, false, false);
		m_cardImageOnly = oldOnly;
		m_coverPortrait = oldPortrait;
		if (hot && m_grid.HotZone() == 1)
		{
			// 커버에 마우스: 테두리 (잠시 뒤 [격자] 영상 카드 팝업)
			CPen pen(PS_SOLID, 2, TCOL(TC_CARDHOT));
			CPen* op = dc->SelectObject(&pen);
			CBrush* ob = static_cast<CBrush*>(dc->SelectStockObject(NULL_BRUSH));
			CRect sr = cols.cover;
			sr.DeflateRect(1, 1);
			dc->RoundRect(sr, CPoint(radius, radius));
			dc->SelectObject(op);
			dc->SelectObject(ob);
		}
	}

	// 제목 (여러 줄)
	{
		CString title = v.title.IsEmpty() ? v.FileName() : v.title;
		title.Replace(L"\r\n", L" ");
		title.Replace(L'\n', L' ');
		dc->SelectObject(&m_lblFont);
		dc->SetTextColor(TCOL(TC_TEXT));
		CRect tr = cols.title;   // 정보 칸 셋째 줄부터 아래 끝까지 (위쪽 정렬, 넘치면 …)
		if (!tr.IsRectEmpty())
			TextFB::DrawFmt(dc, title, tr, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_EDITCONTROL | DT_END_ELLIPSIS | DT_NOPREFIX);
	}

	// 출연 배우: 배우 칩 (영상 상세와 같은 모양 - 성별 기호 + 이름), 한 명씩 줄마다, 넘치면 "+N"
	{
		dc->SelectObject(&m_listFont);
		const std::vector<LabelChip> chips = LabelActorChips(row, cols.actors);
		if (chips.empty())
		{
			dc->SetTextColor(TCOL(TC_SUB));
			drawBlock(L"-", cols.actors, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
		}
		for (size_t i = 0; i < chips.size(); ++i)
		{
			const LabelChip& c = chips[i];
			const bool chipHot = hot && m_grid.HotPart() == kLabelActorPart + static_cast<int>(i) && c.actor >= 0;
			CBrush br(TCOL(TC_LIGHT));
			CPen pen(PS_SOLID, 1, chipHot ? TCOL(TC_CARDHOT) : TCOL(TC_LIGHT));
			CBrush* ob = dc->SelectObject(&br);
			CPen* op = dc->SelectObject(&pen);
			dc->RoundRect(c.rc, CPoint(6, 6));
			dc->SelectObject(ob);
			dc->SelectObject(op);
			CRect tr = c.rc;
			tr.left += 8;
			tr.right -= 6;
			if (!c.tag.IsEmpty() && m_actorChips.m_iconWidth && m_actorChips.m_drawIcon)
			{
				const int ih = c.rc.Height() - 4;
				const int iw = m_actorChips.m_iconWidth(c.tag, ih);
				if (iw > 0)
				{
					const int il = static_cast<int>(c.rc.left) + 5, it = static_cast<int>(c.rc.top) + 2;
					const CRect ir(il, it, (std::min)(il + iw, static_cast<int>(tr.right)), it + ih);
					m_actorChips.m_drawIcon(dc, c.tag, ir);
					tr.left = ir.right + 4;
				}
			}
			dc->SetTextColor(c.actor >= 0 || c.tag.IsEmpty() ? TCOL(TC_DARK) : TCOL(TC_SUB));
			TextFB::Draw(dc, c.text, tr, DT_LEFT, true);
		}
	}

	// 발매일
	{
		const CString rel = v.pending ? CString(L"● 임시") : (v.release.IsEmpty() ? CString(L"-") : v.release);
		dc->SelectObject(&m_lblFont);
		dc->SetTextColor(v.release.IsEmpty() && !v.pending ? TCOL(TC_SUB) : TCOL(TC_ACCENTTEXT));   // 정보 칸 둘째 줄 (영상 카드처럼 강조색)
		TextFB::Draw(dc, rel, cols.release, DT_LEFT, true);   // 세로 가운데 한 줄 (● 등 글꼴 대체)
	}
	dc->RestoreDC(saved);
}

void CRuliTissueDlg::DrawShotBadge(CDC* dc, int row, const CRect& card)
{
	CRect badge;
	CString t;
	int pos = 0;
	if (!ShotBadgeRect(row, card, badge, &t, &pos))
		return;
	const int saved = dc->SaveDC();
	dc->IntersectClipRect(card);   // 연도별 보기의 작은 카드에서도 카드 밖으로 넘치지 않게
	CBrush br(RGB(0x10, 0x14, 0x18));
	CPen pen(PS_SOLID, 1, pos > 0 ? TCOL(TC_BORDER) : kButtonColor);   // 대기 = 회색 테두리, 추출 중 = 파란 테두리
	CBrush* ob = dc->SelectObject(&br);
	CPen* op = dc->SelectObject(&pen);
	dc->RoundRect(badge, CPoint(DX(4), DX(4)));
	dc->SelectObject(ob);
	dc->SelectObject(op);
	CFont* pf = dc->SelectObject(&m_vcardSubFont);   // 굵은 글꼴
	dc->SetBkMode(TRANSPARENT);
	dc->SetTextColor(pos > 0 ? TCOL(TC_SUB) : RGB(255, 255, 255));
	CRect tr = badge;
	TextFB::DrawFmt(dc, t, tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	dc->SelectObject(pf);
	dc->RestoreDC(saved);
}

CBitmap* CRuliTissueDlg::GetVideoCover(int itemIdx, int w, int h, bool* loading, bool prefetch)
{
	if (loading)
		*loading = false;
	if (itemIdx < 0 || itemIdx >= static_cast<int>(m_lib.items.size()) || w <= 0 || h <= 0)
		return nullptr;
	CString key;
	key.Format(L"%s|%dx%d%s%s", static_cast<LPCWSTR>(m_lib.items[itemIdx].path), w, h, m_coverPortrait ? L"|p" : L"", m_coverFill ? L"|f" : L"");   // |p = 세로 카드용으로 자름, |f = 가득 채우게 자름
	key.MakeLower();
	auto it = m_videoCovers.find(key);
	if (it != m_videoCovers.end())
	{
		if (!prefetch)
			m_coverUse[key] = ++m_coverTick;
		return it->second.get();   // 이미지가 없으면 nullptr 이 저장되어 있음
	}

	if (m_videoCovers.size() > 600)
	{
		// 메모리 제한: 오래 안 쓴 것 200개만 지움 (전부 지우면 보이는 카드까지 다시 읽느라 깜빡임)
		std::vector<std::pair<UINT64, CString>> order;
		order.reserve(m_videoCovers.size());
		for (const auto& kv : m_videoCovers)
		{
			auto u = m_coverUse.find(kv.first);
			order.emplace_back(u != m_coverUse.end() ? u->second : 0, kv.first);
		}
		std::sort(order.begin(), order.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
		for (size_t i = 0; i < order.size() && i < 200; ++i)
		{
			m_videoCovers.erase(order[i].second);
			m_coverUse.erase(order[i].second);
		}
	}

	if (loading)
		*loading = true;
	if (!m_coverPending.insert(key).second)
	{
		// 이미 대기 중: 지금 보이는 카드가 요청하면 맨 뒤(다음 차례)로 옮김 (미리 읽기로 앞쪽에 넣어 둔 것)
		if (!prefetch && m_coverQ)
		{
			std::lock_guard<std::mutex> lock(m_coverQ->mx);
			auto& q = m_coverQ->q;
			for (auto it = q.begin(); it != q.end(); ++it)
			{
				if (it->key == key)
				{
					if (std::next(it) != q.end())
					{
						CoverJob job = *it;
						q.erase(it);
						q.push_back(job);
					}
					break;
				}
			}
		}
		return nullptr;            // 이미 읽는 중
	}

	if (!m_coverQ)
	{
		// 처음 요청할 때 읽기 스레드 2개 시작 (창을 닫을 때 끝날 때까지 기다림)
		m_coverQ = std::make_shared<CoverQueue>();
		m_coverQ->hwnd = GetSafeHwnd();
		for (int n = 0; n < 2; ++n)
		{
			std::shared_ptr<CoverQueue> q = m_coverQ;
			m_coverThreads.emplace_back([q]()
			{
				const HRESULT hr = ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);   // WIC
				for (;;)
				{
					CoverJob job;
					{
						std::unique_lock<std::mutex> lock(q->mx);
						q->cv.wait(lock, [&q]() { return q->stop || !q->q.empty(); });
						if (q->stop)
							break;
						job = q->q.back();   // 최근 요청 먼저
						q->q.pop_back();
					}
					CoverResult* r = new CoverResult;
					r->key = job.key;
					r->gen = job.gen;
					r->item = job.item;
					// 세로 칸([패키지] · [레이블] · [세로] 격자): 세로 커버(파일명_V) 가 있으면 그것을 그대로
					const CString vfile = job.portrait ? FindVerticalImageFor(job.videoPath) : CString();
					CString vcache;   // 이동식 디스크 영상의 세로 커버 캐시 (가로 캐시 이름 + "_V")
					if (job.portrait && !job.cacheFile.IsEmpty())
					{
						const int dot = job.cacheFile.ReverseFind(L'.');
						vcache = (dot > 0) ? job.cacheFile.Left(dot) + L"_V" + job.cacheFile.Mid(dot) : job.cacheFile + L"_V";
					}
					const CString file = vfile.IsEmpty() ? FindImageFor(job.videoPath) : vfile;
					if (!vfile.IsEmpty())
					{
						r->bmp = MakeCoverBitmap(vfile, job.w, job.h, kThumbBackColor, true, true);
						if (r->bmp && !vcache.IsEmpty() && !::PathFileExistsW(vcache))
							CVideoLibrary::SaveCoverCache(vfile, vcache);
					}
					else if (!vcache.IsEmpty() && !::PathFileExistsW(job.videoPath) && ::PathFileExistsW(vcache))
						r->bmp = MakeCoverBitmap(vcache, job.w, job.h, kThumbBackColor, true, true);   // 디스크 연결 안 됨 → 캐시의 세로 커버
					else if (!file.IsEmpty())
					{
						r->bmp = MakeCoverBitmap(file, job.w, job.h, kThumbBackColor, job.portrait, false, job.fill);
						// 이동식 디스크 영상: 커버를 캐시에 보관 (디스크를 빼도 표시)
						if (r->bmp && !job.cacheFile.IsEmpty() && !::PathFileExistsW(job.cacheFile))
							CVideoLibrary::SaveCoverCache(file, job.cacheFile);
					}
					else if (!job.cacheFile.IsEmpty() && ::PathFileExistsW(job.cacheFile))
						r->bmp = MakeCoverBitmap(job.cacheFile, job.w, job.h, kThumbBackColor, job.portrait, false, job.fill);   // 디스크 연결 안 됨 → 캐시의 커버
					if (!::IsWindow(q->hwnd) || !::PostMessageW(q->hwnd, WM_APP_COVER_READY, 0, reinterpret_cast<LPARAM>(r)))
					{
						if (r->bmp) ::DeleteObject(r->bmp);
						delete r;
						break;
					}
				}
				if (SUCCEEDED(hr))
					::CoUninitialize();
			});
		}
	}
	{
		std::lock_guard<std::mutex> lock(m_coverQ->mx);
		CoverJob job;
		job.key = key;
		job.videoPath = m_lib.items[itemIdx].path;
		job.w = w;
		job.h = h;
		job.gen = m_coverGen;
		job.item = itemIdx;
		job.cacheFile = m_lib.CoverCacheFile(job.videoPath);   // 이동식 디스크 영상이면 커버 캐시 파일
		job.portrait = m_coverPortrait;
		job.fill = m_coverFill && !m_coverPortrait;
		if (prefetch)
			m_coverQ->q.push_front(job);   // 미리 읽기: 보이는 카드 다음에
		else
			m_coverQ->q.push_back(job);
		// 빠르게 스크롤하면 지나간 카드 요청이 쌓임 → 오래된 것은 버림 (다시 보이면 다시 요청)
		while (m_coverQ->q.size() > 120)
		{
			m_coverPending.erase(m_coverQ->q.front().key);
			m_coverQ->q.pop_front();
		}
	}
	m_coverQ->cv.notify_one();
	return nullptr;
}

void CRuliTissueDlg::DrawStudioMark(CDC* dc, const CRect& img, const CString& studio, const CString& label)
{
	CString name = studio, lname = label;
	name.Trim();
	lname.Trim();
	if (name.IsEmpty() && lname.IsEmpty())
		return;
	const int margin = DX(4);
	// 레이블이 있으면 레이블 이미지 (없으면 제작사 이미지), 둘 다 없으면 이름 글자 (레이블 이름 우선)
	Gdiplus::Bitmap* logo = nullptr;
	if (!lname.IsEmpty())
	{
		logo = GetStudioLogo(m_lib.LabelImage(lname));   // 레이블 = 품번 DB 의 레이블 대표 이미지
	}
	if (!logo && !name.IsEmpty())
	{
		const int n = m_lib.FindNamed(LIST_STUDIO, name);
		logo = (n >= 0) ? GetStudioLogo(m_lib.studios[n].image) : nullptr;
	}
	if (!lname.IsEmpty())
		name = lname;
	if (logo && logo->GetWidth() > 0 && logo->GetHeight() > 0)
	{
		// 이미지 오른쪽 위: 폭 38% · 높이 24% 안에 비율 유지, 75% 불투명
		const double maxW = img.Width() * 0.38, maxH = img.Height() * 0.24;
		const double lw = logo->GetWidth(), lh = logo->GetHeight();
		const double scale = (std::min)(maxW / lw, maxH / lh);
		const int w = (std::max)(1, static_cast<int>(lw * scale));
		const int h = (std::max)(1, static_cast<int>(lh * scale));
		const int x = img.right - margin - w;
		const int y = img.top + margin;

		// 줄이기(고품질) + 75% 불투명은 처음 한 번만 해서 보관 → 그릴 때는 크기 그대로 복사 (스크롤 중 CPU 사용량 줄임)
		CString key;
		key.Format(L"%p|%dx%d", static_cast<void*>(logo), w, h);
		Gdiplus::Bitmap* mark = nullptr;
		auto it = m_logoMarks.find(key);
		if (it != m_logoMarks.end())
			mark = it->second.get();
		else
		{
			if (m_logoMarks.size() > 400)
				m_logoMarks.clear();
			auto bmp = std::make_unique<Gdiplus::Bitmap>(w, h, PixelFormat32bppPARGB);
			{
				Gdiplus::Graphics bg(bmp.get());
				bg.Clear(Gdiplus::Color(0, 0, 0, 0));
				bg.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
				bg.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
				Gdiplus::ColorMatrix cm = {
					1, 0, 0, 0, 0,
					0, 1, 0, 0, 0,
					0, 0, 1, 0, 0,
					0, 0, 0, 0.75f, 0,
					0, 0, 0, 0, 1 };
				Gdiplus::ImageAttributes attr;
				attr.SetColorMatrix(&cm);
				bg.DrawImage(logo, Gdiplus::Rect(0, 0, w, h), 0, 0, static_cast<INT>(lw), static_cast<INT>(lh), Gdiplus::UnitPixel, &attr);
			}
			if (bmp->GetLastStatus() != Gdiplus::Ok)
				bmp.reset();
			mark = bmp.get();
			m_logoMarks[key] = std::move(bmp);
		}
		if (mark)
		{
			Gdiplus::Graphics g(dc->GetSafeHdc());
			g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
			g.SetCompositingQuality(Gdiplus::CompositingQualityHighSpeed);
			g.DrawImage(mark, x, y, w, h);   // 크기 그대로 (다시 줄이지 않음)
		}
		return;
	}

	// 스튜디오 이미지가 없으면 이름을 반투명 글자로
	EnsureGdiPlus();
	LOGFONT lf = {};
	m_cardNameFont.GetLogFont(&lf);
	Gdiplus::Graphics g(dc->GetSafeHdc());
	g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
	Gdiplus::Font font(dc->GetSafeHdc(), &lf);
	Gdiplus::RectF box(static_cast<Gdiplus::REAL>(img.left + margin), static_cast<Gdiplus::REAL>(img.top + margin),
		static_cast<Gdiplus::REAL>(img.Width() - margin * 2), static_cast<Gdiplus::REAL>(img.Height() / 3));
	Gdiplus::StringFormat fmt;
	fmt.SetAlignment(Gdiplus::StringAlignmentFar);           // 오른쪽 정렬
	fmt.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
	fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
	Gdiplus::SolidBrush shadow(Gdiplus::Color(140, 0, 0, 0));
	Gdiplus::RectF sbox = box;
	sbox.Offset(1.0f, 1.0f);
	g.DrawString(name, -1, &font, sbox, &fmt, &shadow);
	Gdiplus::SolidBrush brush(Gdiplus::Color(190, 255, 255, 255));
	g.DrawString(name, -1, &font, box, &fmt, &brush);
}

void CRuliTissueDlg::DrawPartZones(CDC* dc, int row, const CRect& rc, const CRect& img, int radius, bool show)
{
	const int gIdx = GridIdxOf(row);
	// 분할 영상 합쳐 보기: 이미지 위에 마우스를 올리면 파트 수만큼 좌우 칸 + 반투명 번호 (올라간 칸은 밝게, 고른 파트 칸은 아래 파란 줄)
	const auto partsIt = m_gridParts.find(gIdx);
	const bool merged = (partsIt != m_gridParts.end() && GridRowOf(gIdx) == row);
	int selPart = -1;   // 이 카드에서 고른 파트 (0 부터)
	if (merged)
	{
		const int selRow = GetSelectedRow();
		for (size_t p = 0; p < partsIt->second.size(); ++p)
			if (partsIt->second[p] == selRow) { selPart = static_cast<int>(p); break; }
	}
	if (merged && show)
	{
		EnsureGdiPlus();
		const int n = static_cast<int>(partsIt->second.size());
		const int hotPart = m_grid.HotPart() - 1;
		CRgn clip;
		clip.CreateRoundRectRgn(rc.left, rc.top, rc.right + 1, rc.bottom + 1, radius, radius);
		dc->SelectClipRgn(&clip);
		dc->IntersectClipRect(img);
		{
			Gdiplus::Graphics g(dc->GetSafeHdc());
			g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
			g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
			Gdiplus::SolidBrush dim(Gdiplus::Color(70, 0, 0, 0));
			Gdiplus::SolidBrush hot(Gdiplus::Color(60, 255, 255, 255));
			Gdiplus::Pen sep(Gdiplus::Color(110, 255, 255, 255), 1.0f);
			Gdiplus::FontFamily family(L"Segoe UI");
			const float fs = (std::max)(9.0f, (std::min)(img.Height() * 0.45f, img.Width() / static_cast<float>(n) * 0.6f));
			Gdiplus::Font font(&family, fs, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
			Gdiplus::StringFormat fmt;
			fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
			fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
			for (int p = 0; p < n; ++p)
			{
				const int x0 = img.left + img.Width() * p / n, x1 = img.left + img.Width() * (p + 1) / n;
				const Gdiplus::RectF cell(static_cast<float>(x0), static_cast<float>(img.top), static_cast<float>(x1 - x0), static_cast<float>(img.Height()));
				g.FillRectangle(p == hotPart ? static_cast<Gdiplus::Brush*>(&hot) : static_cast<Gdiplus::Brush*>(&dim), cell);
				if (p > 0)
					g.DrawLine(&sep, static_cast<float>(x0), static_cast<float>(img.top + 2), static_cast<float>(x0), static_cast<float>(img.bottom - 2));
				Gdiplus::SolidBrush text(Gdiplus::Color(p == hotPart ? 235 : 150, 255, 255, 255));
				wchar_t num[8];
				swprintf_s(num, L"%d", p + 1);
				g.DrawString(num, -1, &font, cell, &fmt, &text);
				if (p == selPart)
				{
					Gdiplus::SolidBrush selBar(Gdiplus::Color(230, GetRValue(kButtonColor), GetGValue(kButtonColor), GetBValue(kButtonColor)));
					const float bh = static_cast<float>((std::max)(2, DX(3)));
					g.FillRectangle(&selBar, Gdiplus::RectF(cell.X + 2, cell.GetBottom() - bh - 1, cell.Width - 4, bh));
				}
			}
		}
		dc->SelectClipRgn(nullptr);
	}
}

void CRuliTissueDlg::DrawVideoCard(CDC* dc, int row, const CRect& rc, bool selected, bool focused)
{
	if (row < 0 || row >= static_cast<int>(m_view.size()))
		return;
	DrawVideoCardAt(dc, row, -1, rc, selected, focused);
}

void CRuliTissueDlg::DrawVideoCardAt(CDC* dc, int row, int item, const CRect& rc, bool selected, bool focused)
{
	if (row >= 0)
	{
		if (row >= static_cast<int>(m_view.size()))
			return;
		item = m_view[row];
	}
	if (item < 0 || item >= static_cast<int>(m_lib.items.size()))
		return;
	const int idx = item;
	const VideoItem& v = m_lib.items[idx];
	const int radius = (m_cardImageOnly && VideoWallActive()) ? 0 : DX(4);   // [월 모드]: 빈틈없이 붙이므로 각진 모서리

	// 카드 배경 (둥근 모서리)
	{
		CBrush br(kCardBack);
		CPen pen(PS_SOLID, 1, kCardBack);
		CBrush* ob = dc->SelectObject(&br);
		CPen* op = dc->SelectObject(&pen);
		dc->RoundRect(rc, CPoint(radius, radius));
		dc->SelectObject(ob);
		dc->SelectObject(op);
	}

	// 이미지 (위쪽 모서리 둥글게) - 이미지만 그릴 때(연도별 보기)는 카드 전체가 이미지
	const CRect img(rc.left, rc.top, rc.right, m_cardImageOnly ? rc.bottom : rc.top + m_vcardImgH);
	{
		CRgn clip;
		clip.CreateRoundRectRgn(rc.left, rc.top, rc.right + 1, rc.bottom + 1, radius, radius);
		dc->SelectClipRgn(&clip);
		dc->IntersectClipRect(img);
		bool coverLoading = false;
		if (CBitmap* bmp = GetVideoCover(idx, img.Width(), img.Height(), &coverLoading))
		{
			CDC mem;
			mem.CreateCompatibleDC(dc);
			CBitmap* old = mem.SelectObject(bmp);
			bool online = true;
			if (m_lib.IsRemovableItem(v.path, &online) && !online)
			{
				// 이동식 디스크 연결 안 됨: 캐시의 커버를 반투명으로
				dc->FillSolidRect(img, m_cardFill != CLR_INVALID ? m_cardFill : kThumbBackColor);
				BLENDFUNCTION bf = { AC_SRC_OVER, 0, 100, 0 };
				::AlphaBlend(dc->GetSafeHdc(), img.left, img.top, img.Width(), img.Height(), mem.GetSafeHdc(), 0, 0, img.Width(), img.Height(), bf);
			}
			else
				dc->BitBlt(img.left, img.top, img.Width(), img.Height(), &mem, 0, 0, SRCCOPY);
			mem.SelectObject(old);
			if (m_cardFill != CLR_INVALID)
			{
				// 연도별 보기: 이미지 비율 때문에 남는 빈 영역(위아래 / 좌우)을 배우 이름별 고유색으로
				CRect content = CoverContentRect(static_cast<HBITMAP>(bmp->GetSafeHandle()), kThumbBackColor);
				content.OffsetRect(img.left, img.top);
				content &= img;
				if (content.IsRectEmpty())
					dc->FillSolidRect(img, m_cardFill);
				else
				{
					if (content.top > img.top)       dc->FillSolidRect(img.left, img.top, img.Width(), content.top - img.top, m_cardFill);
					if (content.bottom < img.bottom) dc->FillSolidRect(img.left, content.bottom, img.Width(), img.bottom - content.bottom, m_cardFill);
					if (content.left > img.left)     dc->FillSolidRect(img.left, content.top, content.left - img.left, content.Height(), m_cardFill);
					if (content.right < img.right)   dc->FillSolidRect(content.right, content.top, img.right - content.right, content.Height(), m_cardFill);
				}
			}
		}
		else if (coverLoading)
		{
			// 이미지를 읽는 중: 점 세 개 물결 (타이머로 움직임 - 기본 이미지와 구분되게)
			dc->FillSolidRect(img, kThumbBackColor);
			VectorIcon::LoadingDots(dc, img, RGB(0xA8, 0xB4, 0xBC));
			NoteCoverLoading(idx);
			if (m_popupCardDraw && !m_popupHomeHost)
				m_loadAnimPkg = true;   // [패키지] 팝업 카드 (홈 팝업은 홈 화면이 그 영상으로 다시 그림)
		}
		else
		{
			dc->FillSolidRect(img, m_cardFill != CLR_INVALID ? m_cardFill : kThumbBackColor);   // 연도별 보기: 배우 이름별 고유색
			VectorIcon::Movie(dc, img, RGB(255, 255, 255), 0.78);   // 영상 기본 이미지: 흰 원 + 재생 (원본 SVG 처럼 이미지 높이의 약 71%)
		}
		dc->SelectClipRgn(nullptr);
	}

	if (m_cardImageOnly)
	{
		// [세로] 격자: 분할 영상 합쳐 보기 카드에 마우스를 올리면 카드 전체에 파트 칸 (가로 카드의 이미지 위와 같음)
		if (VideoWallActive() && row >= 0)   // [패키지] 는 파트 칸 없음 (팝업 카드에서 고름)
			DrawPartZones(dc, row, rc, img, radius, m_grid.HotRow() == GridIdxOf(row) && m_grid.HotZone() == 1);
		// 연도별 보기: 이미지만 (로고 · 별점 리본 · 재생 시간 · 아래 글자 없음), 선택 테두리만
		if (selected)
		{
			CPen pen(PS_SOLID, 2, focused ? kButtonColor : TCOL(TC_BORDER));
			CPen* op = dc->SelectObject(&pen);
			CBrush* ob = static_cast<CBrush*>(dc->SelectStockObject(NULL_BRUSH));
			CRect sr = rc;
			sr.DeflateRect(1, 1);
			dc->RoundRect(sr, CPoint(radius, radius));
			dc->SelectObject(op);
			dc->SelectObject(ob);
		}
		if (row >= 0)
			DrawShotBadge(dc, row, rc);   // 스크린샷 추출 "(3/15)" / "(대기 2)" — 커버 이미지 왼쪽 아래
		return;
	}

	// 이미지 위에 마우스를 올리면 이미지만 (로고 · 별점 리본 · 해상도 / 재생 시간이 부드럽게 사라짐 / 나타남)
	const int gIdx = (row >= 0) ? GridIdxOf(row) : -1;   // 격자 칸 (분할 영상 합쳐 보기면 카드 칸, 아니면 행과 같음 - 목록에 없는 영상은 -1)
	const bool imageOnly = !m_popupCardDraw && (m_grid.HotRow() == gIdx && m_grid.HotZone() == 1);   // [패키지] 팝업 카드: 마우스 오버 표시 없음
	int overlayAlpha = 255;   // 0 = 숨김, 255 = 다 보임
	if (!m_popupCardDraw)
	{
		auto fit = m_overlayFade.find(gIdx);   // 격자 칸 기준 (OnTimer 의 페이드도 칸)
		if (fit != m_overlayFade.end())
			overlayAlpha = fit->second;
		if ((imageOnly && overlayAlpha != 0) || (!imageOnly && overlayAlpha != 255))
		{
			m_overlayFade[gIdx] = overlayAlpha;   // 목표까지 타이머로 조금씩 (StepOverlayFade)
			if (!m_fadeTimer)
				m_fadeTimer = SetTimer(kOverlayFadeTimer, 15, nullptr);
		}
	}
	auto drawOverlays = [&](CDC* d, const CRect& rcX, const CRect& imgX)
	{
		// 스튜디오가 지정되어 있으면 이미지 오른쪽 위에 로고(없으면 이름)를 반투명으로
		DrawStudioMark(d, imgX, v.studio, v.label);   // 레이블이 있으면 레이블 이미지

		// 별점: 이미지 왼쪽 위 대각선 리본 (배우 카드와 같은 모양/색)
		DrawRatingRibbon(d, rcX, imgX, radius, v.rating, GetFont());

		// 이동식 디스크에서 등록한 영상: 이미지 왼쪽 아래에 "이동식 디스크" (연결 안 됐으면 "(연결 안 됨)")
		{
			bool online = false;
			if (m_lib.IsRemovableItem(v.path, &online))
			{
				const CString text = online ? CString(L"이동식 디스크") : CString(L"이동식 디스크 (연결 안 됨)");
				CFont* prev = d->SelectObject(&m_vcardSubFont);   // 굵은 글꼴
				const int margin = DX(4);
				const int bh = m_vcardSubLine + DX(1);
				const int tw = d->GetTextExtent(text).cx;
				const CRect box(imgX.left + margin, imgX.bottom - margin - bh, (std::min)(static_cast<int>(imgX.right) - margin, static_cast<int>(imgX.left) + margin + tw + 1), imgX.bottom - margin);
				d->SetBkMode(TRANSPARENT);
				const UINT fmt = DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS;
				CRect sr = box;
				sr.OffsetRect(1, 1);
				d->SetTextColor(RGB(0, 0, 0));
				TextFB::DrawFmt(d, text, sr, fmt);   // 그림자 (밝은 이미지에서도 보이게)
				CRect tr = box;
				d->SetTextColor(online ? RGB(0xFF, 0xC4, 0x5C) : RGB(0xB8, 0xC0, 0xC6));   // 연결됨: 주황 / 연결 안 됨: 회색
				TextFB::DrawFmt(d, text, tr, fmt);
				d->SelectObject(prev);
			}
		}

		// 이미지 오른쪽 아래: 재생 시간(시:분:초)  예) 2:03:15 - 바탕 없이, 글자 뒤에 어두운 그림자 (밝은 이미지에서도 보이게)
		//  (해상도는 품번 줄 오른쪽 끝의 해상도 마크로 옮김 → 이미지 안에서는 뺌)
		//  (설정에서 끄면 읽지도 그리지도 않음 - 파일이 많을 때 처음 로딩 부담)
		if (const CMediaInfoLabel::Info* mi = m_showCardMedia ? CardMediaInfo(v.path) : nullptr)
		{
			const CString res;   // 이미지 안 해상도 글자는 표시 안 함 (해상도 마크)
			CString dur;
			ULONGLONG total100ns = mi->duration100ns;
			{
				// 분할 영상 합쳐 보기(격자의 합친 카드): 파트들 재생 시간의 합 (모든 파트를 읽은 뒤에, 그 전에는 첫 파트만)
				auto pit = m_gridParts.find(gIdx);
				if (pit != m_gridParts.end() && GridRowOf(gIdx) == row && !m_cardImageOnly)
				{
					ULONGLONG sum = 0;
					bool all = true;
					for (int pr : pit->second)
					{
						if (pr < 0 || pr >= static_cast<int>(m_view.size()))
							continue;
						const CMediaInfoLabel::Info* pi = CardMediaInfo(m_lib.items[m_view[pr]].path);   // 없으면 읽기 요청
						if (!pi) { all = false; continue; }
						sum += pi->duration100ns;
					}
					if (all && sum > 0)
						total100ns = sum;
				}
				else if (row < 0 && m_drawParts && m_drawParts->size() >= 2)
				{
					// 목록에 없는 분할 영상 (홈 팝업 카드): 파트들 합
					ULONGLONG sum = 0;
					bool all = true;
					for (int pi : *m_drawParts)
					{
						if (pi < 0 || pi >= static_cast<int>(m_lib.items.size()))
							continue;
						const CMediaInfoLabel::Info* inf = CardMediaInfo(m_lib.items[pi].path);
						if (!inf) { all = false; continue; }
						sum += inf->duration100ns;
					}
					if (all && sum > 0)
						total100ns = sum;
				}
			}
			if (total100ns > 0)
			{
				const ULONGLONG sec = total100ns / 10000000ULL;
				dur.Format(L"%llu:%02llu:%02llu", sec / 3600, (sec / 60) % 60, sec % 60);
			}
			if (!res.IsEmpty() || !dur.IsEmpty())
			{
				CFont* prev = d->SelectObject(&m_vcardSubFont);   // 굵은 글꼴
				const int resW = res.IsEmpty() ? 0 : d->GetTextExtent(res).cx;
				d->SelectObject(GetFont());
				const int gapW = (!res.IsEmpty() && !dur.IsEmpty()) ? DX(3) : 0;
				const int durW = dur.IsEmpty() ? 0 : d->GetTextExtent(dur).cx;
				const int margin = DX(4);
				const int bh = m_vcardSubLine + DX(1);
				const CRect box(imgX.right - margin - (resW + gapW + durW), imgX.bottom - margin - bh, imgX.right - margin, imgX.bottom - margin);
				d->SetBkMode(TRANSPARENT);
				auto shadowText = [d](const CString& s, const CRect& r, COLORREF color)
				{
					const UINT fmt = DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX;
					CRect sr = r;
					sr.OffsetRect(1, 1);
					d->SetTextColor(RGB(0, 0, 0));
					TextFB::DrawFmt(d, s, sr, fmt);   // 그림자
					CRect r2 = r;
					d->SetTextColor(color);
					TextFB::DrawFmt(d, s, r2, fmt);
				};
				int tx = box.left;
				if (!res.IsEmpty())
				{
					d->SelectObject(&m_vcardSubFont);
					shadowText(res, CRect(tx, box.top, tx + resW + 1, box.bottom), RGB(255, 255, 255));
					tx += resW + gapW;
				}
				if (!dur.IsEmpty())
				{
					d->SelectObject(GetFont());
					shadowText(dur, CRect(tx, box.top, tx + durW + 1, box.bottom), RGB(0xE6, 0xEA, 0xEE));
				}
				d->SelectObject(prev);
			}
		}
	};
	if (overlayAlpha >= 255)
		drawOverlays(dc, rc, img);
	else if (overlayAlpha > 0)
	{
		// 이미지 부분을 복사한 임시 그림에 덧그림을 그리고, 그 결과를 투명도(alpha)로 원래 이미지 위에 섞음
		CDC tmp;
		tmp.CreateCompatibleDC(dc);
		CBitmap tbmp;
		tbmp.CreateCompatibleBitmap(dc, img.Width(), img.Height());
		CBitmap* ob = tmp.SelectObject(&tbmp);
		tmp.BitBlt(0, 0, img.Width(), img.Height(), dc, img.left, img.top, SRCCOPY);
		CRect rcX = rc, imgX = img;
		rcX.OffsetRect(-img.left, -img.top);
		imgX.OffsetRect(-img.left, -img.top);
		drawOverlays(&tmp, rcX, imgX);
		tmp.SelectClipRgn(nullptr);
		BLENDFUNCTION bf = { AC_SRC_OVER, 0, static_cast<BYTE>(overlayAlpha), 0 };
		::AlphaBlend(dc->GetSafeHdc(), img.left, img.top, img.Width(), img.Height(), tmp.GetSafeHdc(), 0, 0, img.Width(), img.Height(), bf);
		tmp.SelectObject(ob);
	}

	if (row >= 0)
		DrawPartZones(dc, row, rc, img, radius, imageOnly);   // 분할 영상 합쳐 보기: 파트 칸 (이미지 위에 마우스를 올렸을 때)
	// 아래 순번 · 라벨에서 쓰는 이 카드의 묶음 / 고른 파트
	const auto partsIt = m_gridParts.find(gIdx);
	const bool merged = (partsIt != m_gridParts.end() && GridRowOf(gIdx) == row);
	int selPart = -1;   // 이 카드에서 고른 파트 (0 부터)
	if (merged)
	{
		const int selRow = GetSelectedRow();
		for (size_t p = 0; p < partsIt->second.size(); ++p)
			if (partsIt->second[p] == selRow) { selPart = static_cast<int>(p); break; }
	}

	// 스크린샷 추출 중인 영상: 카드 왼쪽 아래에 "(3/15)", 대기 중인 영상은 "(대기 2)" (더블클릭하면 멈춤 / 대기열에서 뺌)
	if (row >= 0)
		DrawShotBadge(dc, row, rc);

	CFont* normal = GetFont();
	CFont* oldFont = dc->SelectObject(&m_videoTitleFont);   // 제목: 2pt 큰 글꼴
	dc->SetBkMode(TRANSPARENT);
	const int x = rc.left + m_cardPad;
	const int right = rc.right - m_cardPad;
	int y = img.bottom + m_cardPad;

	// 제목 (없으면 파일 이름) - 굵게, 한 줄
	// 카드 첫 줄: 제목 대신 품번 (품번이 없으면 제목, 제목도 없으면 파일 이름)
	const CString title = !v.code.IsEmpty() ? v.code : (v.title.IsEmpty() ? v.FileName() : v.title);
	// 품번 오른쪽에 파일 순번 "(2/3)" - 파일 이름의 마지막 '_' 오른쪽 숫자 기준, 같은 묶음 파일이 2개 이상일 때만
	CString partLabel;
	{
		CString key;
		int num = 0;
		// 합쳐 보기: 이 카드에서 고른 파트의 순번 (안 골랐으면 첫 파트)
		const CString& labelPath = (merged && selPart > 0) ? m_lib.items[m_view[partsIt->second[selPart]]].path : v.path;
		if (SplitPartName(labelPath, key, num))
		{
			const auto it = m_partTotal.find(key);
			const int total = (it != m_partTotal.end()) ? it->second : 1;
			if (total > 1)
				partLabel.Format(L"(%d/%d)", num, total);
		}
	}
	dc->SetTextColor(kTextColor);
	CRect tr(x, y, right, y + m_videoLineB);
	// 품번 줄 오른쪽 끝: 해상도 마크 - 품번색(플랫) 테두리 안에 [카드 배경색 칸: 1080p (품번색 글자)] [품번색 칸: FHD (카드 배경색 글자)]
	//  (SD 는 연회색, 설정에서 해상도 표시를 끄거나 연결 안 된 이동식 디스크면 없음)
	if (const CMediaInfoLabel::Info* mi = m_showCardMedia ? CardMediaInfo(v.path) : nullptr)
	{
		CString resText;
		const CString grade = mi->ok ? CMediaInfoLabel::GradeText(mi->width, mi->height, &resText) : CString();
		if (!grade.IsEmpty())
		{
			const bool sd = (grade == L"SD");
			const COLORREF face = sd ? RGB(0xB4, 0xBC, 0xC4) : kTextColor;   // 테두리 · 오른쪽 칸 (플랫, 품번 글자색)
			const COLORREF txt  = face;                                                  // 검은 칸의 글자
			CFont* pf = dc->SelectObject(&m_vcardSubFont);   // 굵은 글꼴
			const CSize rs = dc->GetTextExtent(resText);
			const CSize gs = dc->GetTextExtent(grade);
			const int frame = (std::max)(1, DX(2) - 1);       // 테두리 두께
			const int padX = DX(3);
			const int bh = (std::min)(static_cast<int>(tr.Height()), static_cast<int>((std::max)(rs.cy, gs.cy)) + DY(2));
			const int darkW = rs.cx + padX * 2;
			const int goldW = gs.cx + padX * 2;
			const int bw = frame + darkW + goldW + frame / 2;
			CRect badge(tr.right - bw, tr.top + (tr.Height() - bh) / 2, tr.right, 0);
			badge.bottom = badge.top + bh;
			if (badge.left > tr.left + DX(24))   // 카드가 아주 좁으면 생략
			{
				// 안쪽 칸 (크기 고정)
				const int inset = (std::max)(1, frame - 1);
				CRect dark(badge.left + inset, badge.top + inset, badge.left + frame + darkW + (frame - inset), badge.bottom - inset);
				// 바깥 사각형: 사방으로 1px 줄임 (안쪽 칸보다 작아지지는 않음)
				CRect outer = badge;
				outer.DeflateRect(1, 1);
				outer.left = (std::min)(outer.left, dark.left);
				outer.top = (std::min)(outer.top, dark.top);
				outer.bottom = (std::max)(outer.bottom, dark.bottom);
				outer.right = (std::max)(outer.right, dark.right + 1);
				dc->FillSolidRect(outer, face);      // 품번색 바탕 (테두리 + 오른쪽 칸), 각진 모서리
				dc->FillSolidRect(dark, kCardBack);   // 안쪽 칸: 카드 배경색
				dc->SetBkMode(TRANSPARENT);
				dc->SetTextColor(txt);
				TextFB::DrawFmt(dc, resText, dark, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
				CRect gold(dark.right, outer.top, outer.right, outer.bottom);
				dc->SetTextColor(kCardBack);   // 등급 글자: 카드 배경색
				TextFB::DrawFmt(dc, grade, gold, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
				tr.right = badge.left - DX(4);   // 품번은 마크 왼쪽까지
			}
			dc->SelectObject(pf);
			dc->SetTextColor(kTextColor);
		}
	}
	if (partLabel.IsEmpty())
		TextFB::Draw(dc, title, tr, DT_LEFT, true);   // 글꼴 대체 (일본어 한자 등)
	else
	{
		const int labelW = TextFB::Width(dc, partLabel);
		const int gapW = DX(3);
		CRect cr = tr;
		cr.right = (std::max)(cr.left, tr.right - labelW - gapW);   // 순번이 잘리지 않게 품번 쪽을 줄임
		const int codeW = (std::min)(TextFB::Width(dc, title), cr.Width());
		TextFB::Draw(dc, title, cr, DT_LEFT, true);
		CRect lr(tr.left + codeW + gapW, tr.top, tr.right, tr.bottom);
		dc->SetTextColor(kCardSub);
		TextFB::Draw(dc, partLabel, lr, DT_LEFT, false);
	}
	y += m_videoLineB + DX(2);

	// 발매일, 임시 항목은 예전처럼 "● 임시 (정보 저장 전)" (강조색)
	dc->SelectObject(&m_vcardSubFont);   // 발매일 · 제목: 기본보다 1pt 큰 굵은 글꼴
	CRect dr(x, y, right, y + m_vcardSubLine);
	if (v.pending)
	{
		dc->SetTextColor(TCOL(TC_ACCENTTEXT));
		TextFB::DrawFmt(dc, L"● 임시 (정보 저장 전)", dr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
	}
	else
	{
		// 발매일 줄 오른쪽 끝 (품번 줄 해상도 마크 아래): 검열 정보 - 설정 창의 검열 정보 언어로
		if (v.censor > 0)
		{
			const CString cname = CVideoLibrary::CensorName(v.censor);
			const COLORREF ccol = CensorColor(v.censor);
			const int cw = TextFB::Width(dc, cname);
			const int padX = DX(3);
			TEXTMETRIC ctm = {};
			dc->GetTextMetrics(&ctm);
			const int bh = (std::min)(static_cast<int>(dr.Height()), static_cast<int>(ctm.tmHeight) + DY(2));
			// 사각형 (검열 색으로 채움, 글자는 카드 배경색 = 반전) - 해상도 마크와 같은 오른쪽 끝
			CRect box(right - cw - padX * 2, dr.top + (dr.Height() - bh) / 2, right, 0);
			box.bottom = box.top + bh;
			if (box.left > dr.left + DX(30))   // 카드가 아주 좁으면 생략
			{
				dc->FillSolidRect(box, ccol);      // 검열 색으로 전체 칠함
				dc->SetTextColor(kCardBack);       // 글자: 카드 배경색 (반전)
				TextFB::Draw(dc, cname, CRect(box.left + padX, box.top, box.right - padX + 1, box.bottom), DT_LEFT, false);   // 일본어 글꼴 대체
				dr.right = box.left - DX(4);   // 발매일은 그 왼쪽까지
			}
		}
		dc->SetTextColor(kCardSub);
		TextFB::DrawFmt(dc, v.release, dr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
	}
	y += m_vcardSubLine + m_vcardMemoGap;   // 발매일과 제목 사이 2pt 더

	// 제목 3줄 (메모 대신, 제목이 없으면 빈칸) - 일본어 한자 등은 글꼴 대체로 그리고, 줄바꿈은 직접 계산
	{
		CString rest = v.title;
		rest.Replace(L"\r\n", L" ");
		rest.Replace(L'\n', L' ');
		rest.Trim();
		dc->SetTextColor(TCOL(TC_LIGHT));
		const int lineW = right - x;
		// 줄바꿈 계산(글자 폭을 한 글자씩 잼)은 제목 · 폭 · 글꼴 높이별로 한 번만 하고 보관 (스크롤 중 CPU 사용량 줄임)
		CString lkey;
		lkey.Format(L"%d|%d|", lineW, m_vcardSubLine);
		lkey += rest;
		auto lit = m_titleLines.find(lkey);
		if (lit == m_titleLines.end())
		{
			if (m_titleLines.size() > 3000)
				m_titleLines.clear();
			std::vector<CString> lines;
			CString r = rest;
			for (int line = 0; line < 3 && !r.IsEmpty() && lineW > 0; ++line)
			{
				if (line == 2 || TextFB::Width(dc, r) <= lineW)
				{
					lines.push_back(r);   // 마지막 줄: 넘치면 그릴 때 "…"
					break;
				}
				// 이 줄에 들어가는 글자 수 (최소 1자), 가능하면 공백에서 끊음
				int fit = 1;
				while (fit < r.GetLength() && TextFB::Width(dc, r.Left(fit + 1)) <= lineW)
					++fit;
				const int sp = r.Left(fit + 1).ReverseFind(L' ');
				if (sp > 0 && sp <= fit)
					fit = sp;
				lines.push_back(r.Left(fit));
				r = r.Mid(fit);
				r.TrimLeft();
			}
			lit = m_titleLines.emplace(lkey, std::move(lines)).first;
		}
		const std::vector<CString>& lines = lit->second;
		for (size_t line = 0; line < lines.size(); ++line)
		{
			CRect lr(x, y + m_vcardSubLine * static_cast<int>(line), right, y + m_vcardSubLine * static_cast<int>(line + 1));
			TextFB::Draw(dc, lines[line], lr, DT_LEFT, line + 1 == lines.size());   // 마지막 줄만 "…"
		}
	}
	y += m_vcardSubLine * 3 + m_cardPad;
	dc->SelectObject(normal);   // 아래 개수 줄은 기본 글꼴

	// 구분선
	dc->FillSolidRect(rc.left, y, rc.Width(), 1, kCardLine);
	y += 1 + m_cardPad;

	// 태그 수 · 배우 수 · 물방울 카운트 (가운데, 0 이면 생략)
	const int tags = static_cast<int>(CVideoLibrary::SplitList(v.tags).size());
	const int actors = static_cast<int>(CVideoLibrary::SplitList(v.actors).size());
	const int drops = v.oCount;
	const int plays = v.playCount;   // 재생 횟수 (원 + 삼각형 아이콘)
	CString tText, aText, oText, pText;
	tText.Format(L"%d", tags);
	aText.Format(L"%d", actors);
	oText.Format(L"%d", drops);
	pText.Format(L"%d", plays);
	const int iconR = (std::max)(4, m_cardLine * 2 / 5);
	const int gapIcon = DX(3), gapGroup = DX(10);
	int total = 0;
	if (tags > 0)
		total += iconR * 2 + gapIcon + dc->GetTextExtent(tText).cx;
	if (actors > 0)
		total += (total > 0 ? gapGroup : 0) + iconR * 2 + gapIcon + dc->GetTextExtent(aText).cx;
	if (drops > 0)
		total += (total > 0 ? gapGroup : 0) + iconR * 2 + gapIcon + dc->GetTextExtent(oText).cx;
	if (plays > 0)
		total += (total > 0 ? gapGroup : 0) + iconR * 2 + gapIcon + dc->GetTextExtent(pText).cx;
	int sx = rc.left + (rc.Width() - total) / 2;
	const int cy = y + m_cardLine / 2;
	dc->SetTextColor(kTextColor);
	if (tags > 0)
	{
		HotCountBack(dc, m_grid, sx, iconR * 2 + gapIcon + dc->GetTextExtent(tText).cx, y);   // 마우스 오버 = 배경
		DrawTagIcon(dc, sx + iconR, cy, iconR, kCardIcon, kCardBack);
		sx += iconR * 2 + gapIcon;
		dc->TextOut(sx, y, tText);
		sx += dc->GetTextExtent(tText).cx + gapGroup;
	}
	if (actors > 0)
	{
		HotCountBack(dc, m_grid, sx, iconR * 2 + gapIcon + dc->GetTextExtent(aText).cx, y);
		DrawPersonIcon(dc, sx + iconR, cy, iconR, kCardIcon);
		sx += iconR * 2 + gapIcon;
		dc->TextOut(sx, y, aText);
		sx += dc->GetTextExtent(aText).cx + gapGroup;
	}
	if (drops > 0)
	{
		HotCountBack(dc, m_grid, sx, iconR * 2 + gapIcon + dc->GetTextExtent(oText).cx, y);
		VectorIcon::Drops(dc, CRect(sx - 1, cy - iconR - 1, sx + iconR * 2 + 2, cy + iconR + 2), kCardIcon);   // 물방울 카운트
		sx += iconR * 2 + gapIcon;
		dc->TextOut(sx, y, oText);
		sx += dc->GetTextExtent(oText).cx + gapGroup;
	}
	if (plays > 0)
	{
		// 재생 횟수: 꽉 찬 원 + 카드 배경색으로 뚫은 삼각형 (태그 · 배우 아이콘처럼 채운 모양 - 선 모양은 작아서 잘 안 보였음)
		//  마우스 오버 = 다른 집계처럼 둥근 배경 (뚫은 삼각형도 그 배경색으로)
		const bool playHot = [&]()
		{
			CPoint pt;
			::GetCursorPos(&pt);
			CWnd* host = m_popupHomeHost ? m_homeView.PopupWindow() : (m_popupCardDraw ? static_cast<CWnd*>(&m_pkgPopup) : static_cast<CWnd*>(&m_grid));
			if (!host || !host->GetSafeHwnd())
				return false;
			host->ScreenToClient(&pt);
			const CRect hb(sx - DX(3), y - m_cardPad / 2, sx + iconR * 2 + gapIcon + dc->GetTextExtent(pText).cx + DX(3), y + m_cardLine + m_cardPad / 2);
			return hb.PtInRect(pt) != FALSE;
		}();
		HotCountBack(dc, m_grid, sx, iconR * 2 + gapIcon + dc->GetTextExtent(pText).cx, y);
		Gdiplus::Graphics g(dc->GetSafeHdc());
		g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
		const Gdiplus::Color c(255, GetRValue(kCardIcon), GetGValue(kCardIcon), GetBValue(kCardIcon));
		const COLORREF holeCol = (playHot && CountHoverAllowed()) ? TCOL(TC_HILITE) : kCardBack;   // 오버 배경 위에서는 구멍도 배경색
		const Gdiplus::Color hole(255, GetRValue(holeCol), GetGValue(holeCol), GetBValue(holeCol));
		const float r = static_cast<float>(iconR) + 0.5f;
		const float px = static_cast<float>(sx + iconR), py = static_cast<float>(cy);
		Gdiplus::SolidBrush br(c);
		g.FillEllipse(&br, px - r, py - r, r * 2.0f, r * 2.0f);
		Gdiplus::SolidBrush hb(hole);
		const float t = r * 0.52f;
		const Gdiplus::PointF tri[] = { { px - t * 0.62f, py - t }, { px + t * 0.95f, py }, { px - t * 0.62f, py + t } };
		g.FillPolygon(&hb, tri, 3);
		sx += iconR * 2 + gapIcon;
		dc->TextOut(sx, y, pText);
	}

	// 선택 테두리
	if (selected)
	{
		CPen pen(PS_SOLID, 2, focused ? kButtonColor : TCOL(TC_BORDER));
		CPen* op = dc->SelectObject(&pen);
		CBrush* ob = static_cast<CBrush*>(dc->SelectStockObject(NULL_BRUSH));
		CRect sr = rc;
		sr.DeflateRect(1, 1);
		dc->RoundRect(sr, CPoint(radius, radius));
		dc->SelectObject(op);
		dc->SelectObject(ob);
	}
	dc->SelectObject(oldFont);
}

void CRuliTissueDlg::DrawActorCard(CDC* dc, int row, const CRect& rc, bool selected, bool focused)
{
	if (row < 0 || row >= static_cast<int>(m_actorRows.size()))
		return;
	const bool hot = (m_actorGrid.HotRow() == row && m_actorGrid.HotPart() == 1);   // 하트 자리에 마우스가 있을 때만
	DrawActorCardFor(dc, m_actorRows[row], rc, selected, focused, hot);
	// 왼쪽 위 체크 칸: 체크했으면 항상, 아니면 그 자리에 마우스가 있을 때만 빈 칸
	const bool checked = IsActorChecked(m_actorRows[row]);
	if (checked || (m_actorGrid.HotRow() == row && m_actorGrid.HotPart() == 2))
		DrawCardCheck(dc, ActorCheckRect(rc), checked);
}

void CRuliTissueDlg::DrawActorCardFor(CDC* dc, int idx, const CRect& rc, bool selected, bool focused, bool heartHot, bool showCounts)
{
	if (idx < 0 || idx >= static_cast<int>(m_lib.actors.size()))
		return;
	const ActorInfo& a = m_lib.actors[idx];
	const int radius = DX(4);

	// 카드 배경 (둥근 모서리), 선택되면 파란 테두리
	{
		CBrush br(kCardBack);
		CPen pen(PS_SOLID, 1, kCardBack);
		CBrush* ob = dc->SelectObject(&br);
		CPen* op = dc->SelectObject(&pen);
		dc->RoundRect(rc, CPoint(radius, radius));
		dc->SelectObject(ob);
		dc->SelectObject(op);
	}

	// 사진 (위쪽 모서리만 둥글게 보이도록 카드 모양으로 잘라 그림)
	const CRect img(rc.left, rc.top, rc.right, rc.top + m_cardImgH);
	{
		CRgn clip;
		clip.CreateRoundRectRgn(rc.left, rc.top, rc.right + 1, rc.bottom + 1, radius, radius);
		dc->SelectClipRgn(&clip);
		dc->IntersectClipRect(img);
		if (CBitmap* bmp = GetActorPortrait(idx, img.Width(), img.Height()))
		{
			CDC mem;
			mem.CreateCompatibleDC(dc);
			CBitmap* old = mem.SelectObject(bmp);
			dc->BitBlt(img.left, img.top, img.Width(), img.Height(), &mem, 0, 0, SRCCOPY);
			mem.SelectObject(old);
		}
		else
		{
			dc->FillSolidRect(img, kCardImage);
			DrawDefaultActorImage(dc, img, a);   // 배우 기본 이미지 (벡터)
		}
		dc->SelectClipRgn(nullptr);
	}

	// 별점: 사진 왼쪽 위 대각선 리본
	DrawRatingRibbon(dc, rc, img, radius, a.rating, GetFont());

	// 즐겨찾기: 오른쪽 위 하트 (지정 = 빨간 하트, 하트 자리에 마우스 오버 = 반투명 회색 하트, 누르면 전환)
	{
		const bool hot = heartHot;
		const CRect heart = ActorHeartRect(rc);
		if (a.favorite)
			DrawHeart(dc, heart, RGB(0xF2, 0x5C, 0x54), 255, true);
		else if (hot)
			DrawHeart(dc, heart, RGB(0xC8, 0xCC, 0xD0), 170, true);
	}

	// 국기: 사진 오른쪽 아래
	const int flag = CCountryCombo::FindCountry(a.nationality);
	if (flag >= 0)
		CCountryCombo::DrawFlag(dc, flag, img.right - m_cardPad - CCountryCombo::kFlagW, img.bottom - m_cardPad - CCountryCombo::kFlagH);

	CFont* normal = GetFont();
	CFont* oldFont = dc->SelectObject(normal);
	dc->SetBkMode(TRANSPARENT);

	// 성별 기호 + 이름(굵게, 흰색), 최대 2줄 (별칭은 표시 안 함)
	int x = rc.left + m_cardPad;
	int y = img.bottom + m_actorNameGap;   // 사진 바로 아래 (기본 여백보다 2pt 좁게)
	const int right = rc.right - m_cardPad;
	int textX = x;
	CString gsym;
	COLORREF gcol = kTextColor;
	if (GenderSymbol(a.gender, gsym, gcol))
	{
		dc->SelectObject(&m_actorSymbolFont);   // 배우 탭 카드: 2pt 큰 성별 기호
		dc->SetTextColor(gcol);
		const int symW = TextFB::Width(dc, gsym);   // ♀ ♂ ⚧ ⚥ ⚲ (글꼴에 없으면 대체 글꼴)
		CRect sr(x, y, x + symW, y + m_actorLineB * 2);   // 이름 첫 두 줄 높이에 맞춰 가운데
		TextFB::Draw(dc, gsym, sr, DT_LEFT, false);
		textX = x + symW + DX(3) + m_vcardMemoGap;   // 성별 기호 오른쪽 여백 (+2pt)
	}

	// 이름에 "(...)" 가 있으면: 첫 줄 = 괄호 앞 이름(굵게), 둘째 줄 = 괄호 안 이름(회색)
	CString mainName = a.name, subName;
	{
		int po = a.name.Find(L'(');
		if (po < 0) po = a.name.Find(L'\xFF08');   // 전각 （
		if (po > 0)
		{
			int pc = a.name.ReverseFind(L')');
			const int pcW = a.name.ReverseFind(L'\xFF09');   // 전각 ）
			if (pcW > pc) pc = pcW;
			if (pc < po) pc = a.name.GetLength();     // 닫는 괄호가 없으면 끝까지
			CString inner = a.name.Mid(po + 1, pc - po - 1);
			inner.Trim();
			CString left = a.name.Left(po);
			left.Trim();
			if (!left.IsEmpty() && !inner.IsEmpty())
			{
				mainName = left;
				subName = inner;
			}
		}
	}
	if (!subName.IsEmpty())
	{
		dc->SelectObject(&m_actorNameFont);
		dc->SetTextColor(kTextColor);
		TextFB::Draw(dc, mainName, CRect(textX, y, right, y + m_actorLineB), DT_LEFT, true);
		// 괄호 안에 쉼표가 있으면 나눠서 줄마다 (최대 2줄, 남는 것은 둘째 줄에 이어서)
		std::vector<CString> parts;
		{
			CString t = subName;
			t.Replace(L'\xFF0C', L',');   // 전각 ，
			t.Replace(L'\x3001', L',');   // 、
			int start = 0;
			for (;;)
			{
				const int comma = t.Find(L',', start);
				CString part = (comma < 0) ? t.Mid(start) : t.Mid(start, comma - start);
				part.Trim();
				if (!part.IsEmpty())
					parts.push_back(part);
				if (comma < 0)
					break;
				start = comma + 1;
			}
		}
		if (parts.size() > 2)
		{
			for (size_t k = 2; k < parts.size(); ++k)
				parts[1] += L", " + parts[k];
			parts.resize(2);
		}
		dc->SelectObject(&m_cardSubFont);   // 기본보다 한 단계 큰 글꼴
		dc->SetTextColor(kCardSub);
		int sy = y + m_actorLineB;
		for (const CString& part : parts)
		{
			TextFB::Draw(dc, part, CRect(textX, sy, right, sy + m_cardSubLine), DT_LEFT, true);
			sy += m_cardSubLine;
		}
	}
	else
	{
		dc->SelectObject(&m_actorNameFont);
		const int width = (std::max)(10, right - textX);
		const CString& name = a.name;
		int lineY = y;
		int pos = 0;
		int lines = 0;
		while (pos < name.GetLength() && lines < 2)
		{
			int end = FitChars(dc, name, pos, width, true);
			CString part = name.Mid(pos, end - pos);
			if (lines == 1 && end < name.GetLength())
			{
				// 둘째 줄에서 넘치면 … 으로 줄임
				CRect tr(textX, lineY, right, lineY + m_actorLineB);
				CString rest = name.Mid(pos);
				dc->SetTextColor(kTextColor);
				TextFB::Draw(dc, rest, tr, DT_LEFT, true);
				pos = name.GetLength();
				++lines;
				break;
			}
			part.TrimRight();
			dc->SetTextColor(kTextColor);
			TextFB::Draw(dc, part, CRect(textX, lineY, right, lineY + m_actorLineB), DT_LEFT, false);   // 글꼴 대체
			pos = end;
			while (pos < name.GetLength() && name[pos] == L' ')
				++pos;
			++lines;
			if (pos < name.GetLength())
				lineY += m_actorLineB;
		}

	}
	y += (std::max)(m_actorLineB * 2, m_actorLineB + m_cardSubLine * 2);   // 이름 영역 (m_cardH 계산과 같게)

	// 나이
	dc->SelectObject(normal);
	const int age = CVideoLibrary::CalcAge(a.birth);
	if (age >= 0)
	{
		CString ageText;
		ageText.Format(L"%d 살", age);
		dc->SetTextColor(kCardSub);
		dc->TextOut(x, y, ageText);
	}
	y += m_cardLine + m_cardPad / 2;

	if (showCounts)   // 영상 상세 배우 칩 팝업에서는 뺌
	{
		// 구분선
		dc->FillSolidRect(rc.left, y, rc.Width(), 1, kCardLine);
		y += 1 + m_cardPad;

		// ▶ 출연 수 (가운데)
		CString key = a.name;
		key.MakeLower();
		auto itc = m_actorCounts.find(key);
		const int videos = (itc != m_actorCounts.end()) ? itc->second : 0;

		CString vText;
		vText.Format(L"%d", videos);
		const int iconR = (std::max)(4, m_cardLine * 2 / 5);
		const int gapIcon = DX(3);
		const int total = iconR * 2 + gapIcon + dc->GetTextExtent(vText).cx;
		int sx = rc.left + (rc.Width() - total) / 2;
		const int cy = y + m_cardLine / 2;
		HotCountBack(dc, m_actorGrid, sx, total, y);   // 마우스 오버 = 배경
		DrawPlayIcon(dc, sx + iconR, cy, iconR, kCardIcon, kCardBack);
		sx += iconR * 2 + gapIcon;
		dc->SetTextColor(kTextColor);
		dc->TextOut(sx, y, vText);
	}

	// 선택 테두리
	if (selected)
	{
		CPen pen(PS_SOLID, 2, focused ? kButtonColor : TCOL(TC_BORDER));
		CPen* op = dc->SelectObject(&pen);
		CBrush* ob = static_cast<CBrush*>(dc->SelectStockObject(NULL_BRUSH));
		CRect sr = rc;
		sr.DeflateRect(1, 1);
		dc->RoundRect(sr, CPoint(radius, radius));
		dc->SelectObject(op);
		dc->SelectObject(ob);
	}
	dc->SelectObject(oldFont);
}

void CRuliTissueDlg::DrawFolderPopup(CDC* dc, const CRect& rc)
{
	CFont* oldFont = dc->SelectObject(GetFont());
	const int lineH = dc->GetTextExtent(L"Ag가").cy;
	const int pad = 10, rowH = lineH + 8, iconSz = lineH + 2, gap = 8;
	dc->SetBkMode(TRANSPARENT);
	// 테두리
	{
		CBrush edge(TCOL(TC_EDGE));
		dc->FrameRect(rc, &edge);
	}
	// 제목
	dc->SelectObject(&m_cardNameFont);
	const int titleH = dc->GetTextExtent(L"Ag가").cy;
	CString title;
	title.Format(L"등록 폴더 %d개", static_cast<int>(m_folderPopupRows.size()));
	dc->SetTextColor(TCOL(TC_TEXT));
	CRect tr(rc.left + pad, rc.top + pad, rc.right - pad, rc.top + pad + titleH);
	TextFB::DrawFmt(dc, title, tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	dc->SelectObject(GetFont());

	int y = tr.bottom + 6;
	if (m_folderPopupRows.empty())
	{
		dc->SetTextColor(TCOL(TC_SUB2));
		CRect er(rc.left + pad, y, rc.right - pad, y + rowH);
		TextFB::DrawFmt(dc, L"등록된 폴더가 없습니다. 눌러서 폴더를 추가하세요.", er, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
	}
	for (const FolderRow& r : m_folderPopupRows)
	{
		const COLORREF text = r.offline ? TCOL(TC_SUB2) : TCOL(TC_TEXT);
		CRect icon(rc.left + pad, y + (rowH - iconSz) / 2, rc.left + pad + iconSz, y + (rowH - iconSz) / 2 + iconSz);
		if (r.removable)    VectorIcon::UsbDrive(dc, icon, text, 1.0);
		else if (r.offline) VectorIcon::FolderWarn(dc, icon, text, 1.0);
		else                VectorIcon::FolderPlay(dc, icon, text, 1.0);
		int right = rc.right - pad;
		if (!r.tag.IsEmpty())
		{
			// 상태는 오른쪽 끝에 붙여 항상 보이게 (경로가 길면 경로 쪽을 … 로 줄임)
			const int tw = dc->GetTextExtent(r.tag).cx;
			const int pathW = dc->GetTextExtent(r.path).cx;
			const int tx = (std::min)(right - tw, static_cast<int>(icon.right) + gap + pathW + gap);   // LONG → int (형 맞춤)
			dc->SetTextColor(r.offline ? RGB(0xF2, 0x9B, 0x54) : TCOL(TC_SUB2));
			CRect sr(tx, y, tx + tw, y + rowH);
			TextFB::DrawFmt(dc, r.tag, sr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
			right = tx - gap;
		}
		dc->SetTextColor(text);
		CRect pr(icon.right + gap, y, right, y + rowH);
		TextFB::DrawFmt(dc, r.path, pr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_PATH_ELLIPSIS);
		y += rowH;
	}
	dc->SelectObject(oldFont);
}

void CRuliTissueDlg::DrawCollectionCover(CDC* dc, const CString& name, const CRect& area, COLORREF back)
{
	UNREFERENCED_PARAMETER(back);   // 예전 읽는 중 흐린 아이콘 색 (지금은 점 세 개 물결)
	// 컬렉션 고유 커버 이미지 → 없으면 대표 영상(컬렉션에 처음 들어 있는 영상)의 커버 → 없거나 읽는 중이면 컬렉션 아이콘
	const int ci = m_lib.FindCollection(name);
	if (ci >= 0 && !m_lib.collectionInfos[ci].image.IsEmpty())
	{
		Gdiplus::Bitmap* img = GetStudioLogo(m_lib.collectionInfos[ci].image);   // 경로별 캐시
		if (img && img->GetWidth() > 0 && img->GetHeight() > 0)
		{
			const double lw = img->GetWidth(), lh = img->GetHeight();
			const double scale = (std::min)(area.Width() / lw, area.Height() / lh);
			const int w = (std::max)(1, static_cast<int>(lw * scale));
			const int h = (std::max)(1, static_cast<int>(lh * scale));
			Gdiplus::Graphics g(dc->GetSafeHdc());
			g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
			g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
			g.DrawImage(img, area.left + (area.Width() - w) / 2, area.top + (area.Height() - h) / 2, w, h);
			return;
		}
	}
	CString key = name;
	key.MakeLower();
	auto it = m_collectionCover.find(key);
	if (it != m_collectionCover.end() && it->second >= 0 && it->second < static_cast<int>(m_lib.items.size()) && area.Width() > 0 && area.Height() > 0)
	{
		bool loading = false;
		if (CBitmap* bmp = GetVideoCover(it->second, area.Width(), area.Height(), &loading))
		{
			CDC mem;
			mem.CreateCompatibleDC(dc);
			CBitmap* old = mem.SelectObject(bmp);
			dc->BitBlt(area.left, area.top, area.Width(), area.Height(), &mem, 0, 0, SRCCOPY);
			mem.SelectObject(old);
			return;
		}
		if (loading)
		{
			VectorIcon::LoadingDots(dc, area, RGB(0xA8, 0xB4, 0xBC));   // 읽는 중: 점 세 개 물결
			NoteCoverLoading(it->second);
			return;
		}
	}
	VectorIcon::Collection(dc, area, RGB(255, 255, 255), 0.55);
}

void CRuliTissueDlg::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDis)
{
	if (nIDCtl == IDC_STATIC_PLAYINFO && lpDis)
	{
		// 물방울 오른쪽 재생 기록: [재생 아이콘] 12 · 2026-11-17 (영상 카드 아래 아이콘과 같은 모양, 기록이 없으면 빈칸)
		CDC* dc = CDC::FromHandle(lpDis->hDC);
		const CRect rc = lpDis->rcItem;
		dc->FillSolidRect(rc, kBackColor);
		const VideoItem* v = (m_curItem >= 0 && m_curItem < static_cast<int>(m_lib.items.size())) ? &m_lib.items[m_curItem] : nullptr;
		if (!v || v->playCount <= 0)
		{
			m_playInfoContentW = 0;
			return;
		}
		const int r = (std::max)(4, (std::min)(static_cast<int>(rc.Height()) / 2 - 2, DX(7)));
		const int cx = rc.left + r + 1, cy = rc.top + rc.Height() / 2;
		const COLORREF hotCol = RGB(0x48, 0xAF, 0xF0);   // 마우스 오버 = 물방울 카운트와 같은 강조색
		{
			Gdiplus::Graphics g(dc->GetSafeHdc());
			g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
			g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
			const COLORREF ic = m_playInfoHover ? hotCol : TCOL(TC_LIGHT);
			const Gdiplus::Color c(255, GetRValue(ic), GetGValue(ic), GetBValue(ic));
			const Gdiplus::Color hole(255, GetRValue(kBackColor), GetGValue(kBackColor), GetBValue(kBackColor));
			const float fr = static_cast<float>(r) + 0.5f;
			Gdiplus::SolidBrush br(c);
			g.FillEllipse(&br, cx - fr, cy - fr, fr * 2.0f, fr * 2.0f);
			Gdiplus::SolidBrush hb(hole);
			const float t = fr * 0.52f;
			const Gdiplus::PointF tri[] = { { cx - t * 0.62f, cy - t }, { cx + t * 0.95f, static_cast<float>(cy) }, { cx - t * 0.62f, cy + t } };
			g.FillPolygon(&hb, tri, 3);
		}
		CFont* old = dc->SelectObject(GetFont());
		dc->SetBkMode(TRANSPARENT);
		CString num;
		num.Format(L"%d", v->playCount);
		CRect tr(cx + r + DX(4), rc.top, rc.right, rc.bottom);
		dc->SetTextColor(m_playInfoHover ? hotCol : kTextColor);
		dc->DrawText(num, tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		tr.left += dc->GetTextExtent(num).cx;
		int contentRight = tr.left;
		if (!v->lastPlayed.IsEmpty() && tr.left < tr.right)
		{
			const CString date = L" · " + v->lastPlayed.Left(10);
			dc->SetTextColor(TCOL(TC_SUB));
			dc->DrawText(date, tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
			contentRight = (std::min)(static_cast<int>(tr.right), static_cast<int>(tr.left) + static_cast<int>(dc->GetTextExtent(date).cx));
		}
		m_playInfoContentW = contentRight - rc.left + 2;
		dc->SelectObject(old);
		return;
	}
	if (nIDCtl == IDC_STATIC_CODE_SERIES && lpDis)
	{
		// 품번 오른쪽: 시리즈 라벨 (보통) + 설명 (회색), 세로 가운데 · 넘치면 "…"
		CDC* dc = CDC::FromHandle(lpDis->hDC);
		const CRect rc = lpDis->rcItem;
		dc->FillSolidRect(rc, kBackColor);
		dc->SetBkMode(TRANSPARENT);
		CFont* old = dc->SelectObject(m_staticCodeSeries.GetFont());
		int x = rc.left;
		if (!m_codeSeriesLabel.IsEmpty())
		{
			dc->SetTextColor(kTextColor);
			TextFB::Draw(dc, m_codeSeriesLabel, CRect(x, rc.top, rc.right, rc.bottom), DT_LEFT, true);
			x += TextFB::Width(dc, m_codeSeriesLabel) + DX(6);
		}
		if (!m_codeSeriesDesc.IsEmpty() && x < rc.right - 8)
		{
			dc->SetTextColor(TCOL(TC_SUB2));
			TextFB::Draw(dc, m_codeSeriesDesc, CRect(x, rc.top, rc.right, rc.bottom), DT_LEFT, true);
		}
		dc->SelectObject(old);
		return;
	}
	if (nIDCtl == IDC_STATIC_NAME && m_nameRich && lpDis)
	{
		CDC* dc = CDC::FromHandle(lpDis->hDC);
		const CRect rc = lpDis->rcItem;
		dc->FillSolidRect(rc, kBackColor);
		dc->SetBkMode(TRANSPARENT);
		CFont* base = m_staticName.GetFont();
		if (!m_nameBoldFont.GetSafeHandle() && base)
		{
			LOGFONT lf = {};
			base->GetLogFont(&lf);
			lf.lfWeight = FW_BOLD;
			m_nameBoldFont.CreateFontIndirect(&lf);
		}
		CFont* old = dc->SelectObject(base);
		int x = rc.left;
		// "스튜디오: " (보통)
		dc->SetTextColor(kTextColor);
		const int pw = TextFB::Width(dc, m_nameRichPrefix);
		TextFB::Draw(dc, m_nameRichPrefix, CRect(x, rc.top, rc.right, rc.bottom), DT_LEFT, true);
		x += pw;
		// 이름 (굵게)
		if (m_nameBoldFont.GetSafeHandle())
			dc->SelectObject(&m_nameBoldFont);
		const int nw = TextFB::Width(dc, m_nameRichName);
		TextFB::Draw(dc, m_nameRichName, CRect(x, rc.top, rc.right, rc.bottom), DT_LEFT, true);
		x += nw;
		// "  (서브이름)" (회색, 남는 폭만큼)
		if (!m_nameRichSub.IsEmpty() && x < rc.right - 8)
		{
			dc->SelectObject(base);
			dc->SetTextColor(TCOL(TC_SUB2));
			TextFB::Draw(dc, L"  (" + m_nameRichSub + L")", CRect(x, rc.top, rc.right, rc.bottom), DT_LEFT, true);
		}
		dc->SelectObject(old);
		return;
	}
	CDialogEx::OnDrawItem(nIDCtl, lpDis);
}

void CRuliTissueDlg::DrawHomePopupCoverOverlay(CDC* dc, int item, const CRect& rc)
{
	// 홈 패키지 팝업 미리보기 재생 중: 재생 창이 커버의 별점 리본을 가리므로 위 글자 창에 다시 그림 (카드와 같은 자리 · 모양)
	if (item < 0 || item >= static_cast<int>(m_lib.items.size()))
		return;
	DrawRatingRibbon(dc, rc, rc, DX(4), m_lib.items[item].rating, GetFont());
}

void CRuliTissueDlg::DrawGridHoverOverlay(CDC* dc)
{
	// [격자] 미리보기 재생 창 위 투명 글자 창: 분할 영상 파트 칸 + 왼쪽 위 체크 칸 (재생 창이 카드 그림을 가리므로 다시 그림)
	if (m_gridPartG < 0)
		return;
	if (m_gridPartShowZones)
		DrawWallPartZones(dc, m_gridPartG, m_gridPartCard);
	if (m_gridPartShowCheck)
		DrawCardCheck(dc, ActorCheckRect(m_gridPartCard), IsVideoCardChecked(m_gridPartG), false);   // 카드 왼쪽 위 = 이미지 왼쪽 위, 색 키 창이라 가장자리 부드럽게 하지 않음
}

void CRuliTissueDlg::DrawCastCard(CDC* dc, int idx, const CRect& rc)
{
	// 출연 배우 팝업 카드: 사진(3:4) + 이름 한 줄만 (별점 · 국기 · 하트 · 나이 없음)
	if (idx < 0 || idx >= static_cast<int>(m_lib.actors.size()))
		return;
	const ActorInfo& a = m_lib.actors[idx];
	const int radius = DX(4);
	{
		CBrush br(kCardBack);
		CPen pen(PS_SOLID, 1, kCardBack);
		CBrush* ob = dc->SelectObject(&br);
		CPen* op = dc->SelectObject(&pen);
		dc->RoundRect(rc, CPoint(radius, radius));
		dc->SelectObject(ob);
		dc->SelectObject(op);
	}
	const CRect img(rc.left, rc.top, rc.right, rc.top + rc.Width() * 4 / 3);
	{
		CRgn clip;
		clip.CreateRoundRectRgn(rc.left, rc.top, rc.right + 1, rc.bottom + 1, radius, radius);
		dc->SelectClipRgn(&clip);
		dc->IntersectClipRect(img);
		if (CBitmap* bmp = GetActorPortrait(idx, img.Width(), img.Height()))
		{
			CDC mem;
			mem.CreateCompatibleDC(dc);
			CBitmap* old = mem.SelectObject(bmp);
			dc->BitBlt(img.left, img.top, img.Width(), img.Height(), &mem, 0, 0, SRCCOPY);
			mem.SelectObject(old);
		}
		else
		{
			dc->FillSolidRect(img, kCardImage);
			DrawDefaultActorImage(dc, img, a);
		}
		dc->SelectClipRgn(nullptr);
	}
	CRect nr(rc.left + DX(3), img.bottom, rc.right - DX(3), rc.bottom);
	dc->SetBkMode(TRANSPARENT);
	dc->SetTextColor(kTextColor);
	CFont* of = dc->SelectObject(GetFont());
	TextFB::DrawFmt(dc, a.name, nr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
	dc->SelectObject(of);
}

void CRuliTissueDlg::DrawWallOverlay(CDC* dc, const CRect& /*rc*/)
{
	// 화면에 보이는 칸마다 왼쪽 아래에 제목 · 출연 배우(한글 이름만) · 발매일 (흰 글자 + 검은 그림자, 칸 폭에서 "…") - 글자 창 좌표 = 격자 클라이언트 좌표
	if (!VideoWallActive() || !m_grid.GetSafeHwnd())
		return;
	CRect client;
	m_grid.GetClientRect(&client);
	dc->SetBkMode(TRANSPARENT);
	const int count = GridGetCount();
	auto line = [&](const CString& text, CRect r)
	{
		if (text.IsEmpty())
			return;
		dc->SetTextColor(RGB(0, 0, 0));          // 그림자 (오른쪽 아래 1px)
		CRect sr = r;
		sr.OffsetRect(1, 1);
		TextFB::Draw(dc, text, sr, DT_LEFT, true);
		dc->SetTextColor(RGB(255, 255, 255));    // 글자
		TextFB::Draw(dc, text, r, DT_LEFT, true);
	};
	for (int g = 0; g < count; ++g)
	{
		CRect card;
		if (!m_grid.GetCardRect(g, card))
			continue;
		CRect vis;
		if (!vis.IntersectRect(card, client))
			continue;
		const int row = GridRowOf(g);
		if (row < 0 || row >= static_cast<int>(m_view.size()))
			continue;
		const VideoItem& v = m_lib.items[m_view[row]];
		CString title = v.title;
		title.Trim();
		if (title.IsEmpty())
		{
			title = v.FileName();
			::PathRemoveExtensionW(title.GetBuffer());
			title.ReleaseBuffer();
		}
		// 배우: 한글 이름만 (괄호 앞 이름 - "이름 (日本語名)" → "이름")
		CString actors;
		for (const CString& a : CVideoLibrary::SplitList(v.actors))
		{
			CString n = a;
			int po = n.Find(L'(');
			const int pw = n.Find(L'\xFF08');   // 전각 괄호
			if (pw >= 0 && (po < 0 || pw < po))
				po = pw;
			if (po > 0)
				n = n.Left(po);
			n.Trim();
			if (n.IsEmpty())
				continue;
			actors += (actors.IsEmpty() ? L"" : L", ") + n;
		}
		const int saved = dc->SaveDC();
		dc->IntersectClipRect(card);   // 칸 밖으로 넘치지 않게
		DrawWallPartZones(dc, g, card);   // 분할 영상을 합친 칸: 마우스가 올라가 있으면 파트 칸
		// 왼쪽 아래에 위→아래 순서(제목 / 배우 / 발매일)로 쌓음 - 칸 높이가 모자라면 위쪽 줄(제목)부터 뺌
		const int pad = DX(4);
		struct L { CString text; CFont* font; int h; };
		std::vector<L> lines;
		const L src[3] = { { title, m_videoTitleFont.GetSafeHandle() ? &m_videoTitleFont : GetFont(), 0 },
		                   { actors, m_vcardSubFont.GetSafeHandle() ? &m_vcardSubFont : GetFont(), 0 },
		                   { v.release, m_vcardSubFont.GetSafeHandle() ? &m_vcardSubFont : GetFont(), 0 } };
		for (const L& l : src)
		{
			if (l.text.IsEmpty())
				continue;
			dc->SelectObject(l.font);
			TEXTMETRIC tm = {};
			dc->GetTextMetrics(&tm);
			lines.push_back({ l.text, l.font, static_cast<int>(tm.tmHeight) + 1 });
		}
		int total = 0;
		for (const L& l : lines)
			total += l.h;
		while (!lines.empty() && total > card.Height() - pad)
		{
			total -= lines.front().h;
			lines.erase(lines.begin());
		}
		int y = card.bottom - pad / 2 - total;
		for (const L& l : lines)
		{
			dc->SelectObject(l.font);
			line(l.text, CRect(card.left + pad, y, card.right - pad, y + l.h));
			y += l.h;
		}
		dc->RestoreDC(saved);
	}
}

void CRuliTissueDlg::DrawWallPartZones(CDC* dc, int g, const CRect& card, int hotPartIn)
{
	// 분할 영상을 합친 칸: 마우스가 올라가 있으면 [격자] 처럼 파트 칸 (구분선 + 번호, 올라간 칸 흰 테두리, 고른 파트 아래 파란 줄)
	//  글자 창은 색 키 투명이라 반투명 칠은 못 함 → 선 · 테두리 · 번호(그림자)로
	//  card: dc 좌표의 칸 자리 ([월 모드] 글자 창 = 격자 클라이언트 좌표 / [격자] 미리보기 위 글자 창 = 그 창 좌표)
	{
		auto pit = m_gridParts.find(g);
		const bool show = (hotPartIn != -2) || (m_grid.HotRow() == g && m_grid.HotZone() == 1);   // [패키지] 팝업 카드: 주인이 정한 파트
		if (pit != m_gridParts.end() && show)
		{
			const int n = static_cast<int>(pit->second.size());
			const int hotPart = (hotPartIn != -2) ? hotPartIn : m_grid.HotPart() - 1;
			const int selRow = GetSelectedRow();
			int selPart = -1;
			for (int pi = 0; pi < n; ++pi)
				if (pit->second[pi] == selRow)
					selPart = pi;
			DrawPartZoneCells(dc, card, n, hotPart, selPart);
		}
	}
}

void CRuliTissueDlg::DrawPartZoneCells(CDC* dc, const CRect& card, int n, int hotPart, int selPart)
{
	// 파트 칸 n 개: 구분선 + 번호(그림자), 올라간 칸 흰 테두리, 고른 파트 아래 파란 줄 (영상 [격자] · [월 모드] · [패키지] 팝업 · 홈 팝업)
	if (n <= 0 || card.IsRectEmpty())
		return;
	{
		{
			EnsureGdiPlus();
			Gdiplus::Graphics gr(dc->GetSafeHdc());
			gr.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
			Gdiplus::FontFamily family(L"Segoe UI");
			const float fs = (std::max)(9.0f, (std::min)(card.Height() * 0.45f, card.Width() / static_cast<float>(n) * 0.6f));
			Gdiplus::Font font(&family, fs, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
			Gdiplus::StringFormat fmt;
			fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
			fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
			const int edge = (std::max)(2, DX(2));
			for (int pi = 0; pi < n; ++pi)
			{
				const int x0 = card.left + card.Width() * pi / n, x1 = card.left + card.Width() * (pi + 1) / n;
				if (pi > 0)
					dc->FillSolidRect(x0, card.top + 2, 1, card.Height() - 4, RGB(235, 235, 235));   // 구분선
				if (pi == hotPart)
				{
					// 올라간 칸: 흰 테두리
					CRect hr(x0 + 1, card.top + 1, x1 - 1, card.bottom - 1);
					CBrush wb(RGB(255, 255, 255));
					for (int k = 0; k < edge; ++k)
					{
						dc->FrameRect(hr, &wb);
						hr.DeflateRect(1, 1);
					}
				}
				wchar_t num[8];
				swprintf_s(num, L"%d", pi + 1);
				const Gdiplus::RectF cell(static_cast<float>(x0), static_cast<float>(card.top), static_cast<float>(x1 - x0), static_cast<float>(card.Height()));
				Gdiplus::RectF shadow = cell;
				shadow.Offset(2.0f, 2.0f);
				Gdiplus::SolidBrush black(Gdiplus::Color(255, 0, 0, 0));
				Gdiplus::SolidBrush white(Gdiplus::Color(255, pi == hotPart ? 255 : 215, pi == hotPart ? 255 : 215, pi == hotPart ? 255 : 215));
				gr.DrawString(num, -1, &font, shadow, &fmt, &black);
				gr.DrawString(num, -1, &font, cell, &fmt, &white);
				if (pi == selPart)
				{
					const int bh = (std::max)(2, DX(3));
					dc->FillSolidRect(x0 + 2, card.bottom - bh - 1, x1 - x0 - 4, bh, kButtonColor);   // 고른 파트
				}
			}
		}
	}
}

void CRuliTissueDlg::DrawListTagChips(CDC* dc, const CRect& cell, const CString& tags)
{
	// 영상 상세 태그 칩과 같은 색 (밝은 칩 + 어두운 글자, 둥근 모서리), × 없음
	const std::vector<CString> list = CVideoLibrary::SplitList(tags);
	if (list.empty())
		return;
	const int saved = dc->SaveDC();
	dc->IntersectClipRect(cell);
	dc->SelectObject(m_listFont.GetSafeHandle() ? &m_listFont : GetFont());   // [리스트] 글꼴 (+1pt)
	dc->SetBkMode(TRANSPARENT);
	TEXTMETRIC tm = {};
	dc->GetTextMetrics(&tm);
	const int chipH = tm.tmHeight + 6, padX = 7, gap = 4, margin = 4;
	const int left = cell.left + margin, right = cell.right - margin;
	// 줄 수: 칸 높이에 들어가는 만큼 (가운데 정렬)
	const int maxLines = (std::max)(1, (cell.Height() - margin * 2 + gap) / (chipH + gap));
	// 배치 먼저 (넘치는 칩 수 셈)
	struct Chip { CRect rc; CString text; };
	std::vector<Chip> chips;
	int x = left, line = 0;
	size_t shown = 0;
	for (size_t i = 0; i < list.size(); ++i)
	{
		CString t = list[i];
		t.Trim();
		if (t.IsEmpty())
			continue;
		const int w = (std::min)(right - left, TextFB::Width(dc, t) + padX * 2);
		if (x > left && x + w > right)
		{
			++line;
			x = left;
		}
		if (line >= maxLines)
			break;
		chips.push_back({ CRect(x, line * (chipH + gap), x + w, line * (chipH + gap) + chipH), t });
		x += w + gap;
		++shown;
	}
	size_t total = 0;
	for (const CString& t : list) { CString s = t; s.Trim(); if (!s.IsEmpty()) ++total; }
	const int lines = chips.empty() ? 0 : (chips.back().rc.top / (chipH + gap) + 1);
	const int top = cell.top + (cell.Height() - (lines * (chipH + gap) - gap)) / 2;
	CString more;
	if (shown < total)
		more.Format(L"+%d", static_cast<int>(total - shown));
	if (!more.IsEmpty() && !chips.empty())
	{
		// 넘친 칩 수: 마지막 줄 끝에 "+N" (자리가 없으면 마지막 칩을 줄여서)
		const int mw = TextFB::Width(dc, more) + 6;
		Chip& last = chips.back();
		if (last.rc.right + gap + mw > right)
			last.rc.right = (std::max)(static_cast<int>(last.rc.left) + padX * 2 + 8, right - gap - mw);   // LONG → int (형 맞춤)
	}
	CBrush br(TCOL(TC_LIGHT));
	CPen pen(PS_SOLID, 1, TCOL(TC_LIGHT));
	CBrush* ob = dc->SelectObject(&br);
	CPen* op = dc->SelectObject(&pen);
	for (const Chip& c : chips)
	{
		CRect r = c.rc;
		r.OffsetRect(0, top);
		dc->RoundRect(r, CPoint(6, 6));
		dc->SetTextColor(TCOL(TC_DARK));
		CRect tr(r.left + padX, r.top, r.right - padX + 2, r.bottom);
		TextFB::Draw(dc, c.text, tr, DT_LEFT, true);   // 글꼴 대체 (일본어 한자 등)
	}
	dc->SelectObject(ob);
	dc->SelectObject(op);
	if (!more.IsEmpty() && !chips.empty())
	{
		CRect r = chips.back().rc;
		r.OffsetRect(0, top);
		dc->SetTextColor(TCOL(TC_SUB2));
		CRect mr(r.right + gap, r.top, right, r.bottom);
		TextFB::Draw(dc, more, mr, DT_LEFT, false);
	}
	dc->RestoreDC(saved);
}

void CRuliTissueDlg::OnNmCustomDrawList(NMHDR* pNMHDR, LRESULT* pResult)
{
	// [리스트]: 기본 그리기(체크 칸 · 선택 색 · 글자)가 끝난 뒤 첫 열에 커버 이미지를 덧그림
	NMLVCUSTOMDRAW* cd = reinterpret_cast<NMLVCUSTOMDRAW*>(pNMHDR);
	*pResult = CDRF_DODEFAULT;
	if (!VideoListActive())
		return;
	switch (cd->nmcd.dwDrawStage)
	{
	case CDDS_PREPAINT:
		*pResult = CDRF_NOTIFYITEMDRAW;
		return;
	case CDDS_ITEMPREPAINT:
		*pResult = CDRF_NOTIFYPOSTPAINT;
		return;
	case CDDS_ITEMPOSTPAINT:
	{
		const int row = static_cast<int>(cd->nmcd.dwItemSpec);
		if (row < 0 || row >= static_cast<int>(m_view.size()))
			return;
		{
			// 별점 열: 상세 별점 컨트롤과 같은 별 (그 칸에 마우스가 있으면 미리 보기)
			CRect band, cell;
			if (ListStarBand(row, band) && m_list.GetSubItemRect(row, LC_RATING, LVIR_BOUNDS, cell))
			{
				CDC* sdc = CDC::FromHandle(cd->nmcd.hdc);
				const int saved = sdc->SaveDC();
				sdc->IntersectClipRect(cell);
				const int shown = (row == m_listStarHoverRow && m_listStarHoverVal >= 0) ? m_listStarHoverVal : m_lib.items[m_view[row]].rating;
				CStarRatingCtrl::DrawStars(sdc, band, shown, 5, RGB(0xFF, 0xC8, 0x1E), RGB(0xE6, 0xEA, 0xEE), kTextColor, m_listFont.GetSafeHandle() ? &m_listFont : GetFont(), !IsItemOffline(m_view[row]));
				sdc->RestoreDC(saved);
			}
		}
		{
			// 품번 열: 굵은 큰 글꼴 + 분할 영상 순번 "(2/3)" 은 회색 (보통 글꼴)
			CRect cell;
			if (m_list.GetSubItemRect(row, LC_CODE, LVIR_BOUNDS, cell))
			{
				CDC* cdc = CDC::FromHandle(cd->nmcd.hdc);
				const int saved = cdc->SaveDC();
				cdc->IntersectClipRect(cell);
				cdc->SetBkMode(TRANSPARENT);
				const VideoItem& cv = m_lib.items[m_view[row]];
				const CString part = ListPartLabel(m_view[row]);
				CRect tr(cell.left + 6, cell.top, cell.right - 4, cell.bottom);
				int x = tr.left;
				if (!cv.code.IsEmpty())
				{
					cdc->SelectObject(m_listCodeFont.GetSafeHandle() ? &m_listCodeFont : &m_listFont);
					cdc->SetTextColor(kTextColor);
					const int partW = part.IsEmpty() ? 0 : TextFB::Width(cdc, L" " + part);
					CRect cr(tr.left, tr.top, (std::max)(static_cast<int>(tr.left), static_cast<int>(tr.right) - partW), tr.bottom);
					TextFB::Draw(cdc, cv.code, cr, DT_LEFT, true);
					x = (std::min)(static_cast<int>(cr.right), static_cast<int>(tr.left) + TextFB::Width(cdc, cv.code));
				}
				if (!part.IsEmpty())
				{
					cdc->SelectObject(m_listFont.GetSafeHandle() ? &m_listFont : GetFont());
					cdc->SetTextColor(TCOL(TC_SUB2));
					CRect pr(x + (cv.code.IsEmpty() ? 0 : 4), tr.top, tr.right, tr.bottom);
					TextFB::Draw(cdc, part, pr, DT_LEFT, false);
				}
				cdc->RestoreDC(saved);
			}
		}
		{
			// 태그 열: 칩 (보기 전용 - 편집은 오른쪽 상세의 태그 칸)
			CRect cell;
			if (m_list.GetSubItemRect(row, LC_TAGS, LVIR_BOUNDS, cell))
				DrawListTagChips(CDC::FromHandle(cd->nmcd.hdc), cell, m_lib.items[m_view[row]].tags);
		}
		CRect rc;
		if (!ListCoverRect(row, rc))
			return;
		CDC* dc = CDC::FromHandle(cd->nmcd.hdc);
		CRect col0;
		m_list.GetSubItemRect(row, 0, LVIR_LABEL, col0);
		const int saved = dc->SaveDC();
		dc->IntersectClipRect(col0);   // 열 폭을 줄여도 옆 열을 덮지 않게
		bool loading = false;
		if (CBitmap* bmp = GetVideoCover(m_view[row], m_listCoverW, m_listCoverH - 4, &loading))
		{
			CDC mem;
			mem.CreateCompatibleDC(dc);
			CBitmap* old = mem.SelectObject(bmp);
			dc->BitBlt(rc.left, rc.top, rc.Width(), rc.Height(), &mem, 0, 0, SRCCOPY);   // 커버 칸 크기 그대로 (열이 좁으면 오른쪽이 잘림)
			mem.SelectObject(old);
		}
		else
		{
			// 읽는 중: 어두운 칸 + 점 세 개 물결 / 이미지 없음: 어두운 칸 + 재생 아이콘
			dc->FillSolidRect(rc, kThumbBackColor);
			if (loading)
			{
				VectorIcon::LoadingDots(dc, rc, RGB(0xA8, 0xB4, 0xBC), 1.3);
				NoteCoverLoading(m_view[row]);
			}
			else
				VectorIcon::Movie(dc, rc, RGB(0xB0, 0xB8, 0xBE), 0.6);
		}
		dc->RestoreDC(saved);
		return;
	}
	default:
		return;
	}
}

void CRuliTissueDlg::OnNmCustomDrawCat(NMHDR* pNMHDR, LRESULT* pResult)
{
	// 제작사 [리스트]: 이름 열은 굵은 큰 글꼴, 첫 열 앞쪽 로고 자리에 로고(레벨 · 레이블 배경색 둥근 칸)
	NMLVCUSTOMDRAW* cd = reinterpret_cast<NMLVCUSTOMDRAW*>(pNMHDR);
	*pResult = CDRF_DODEFAULT;
	if (!StudioListView())
		return;
	const int row = static_cast<int>(cd->nmcd.dwItemSpec);
	switch (cd->nmcd.dwDrawStage)
	{
	case CDDS_PREPAINT:
		*pResult = CDRF_NOTIFYITEMDRAW;
		return;
	case CDDS_ITEMPREPAINT:
		*pResult = CDRF_NOTIFYSUBITEMDRAW | CDRF_NOTIFYPOSTPAINT;
		return;
	case CDDS_ITEMPREPAINT | CDDS_SUBITEM:
	{
		CFont* f = (cd->iSubItem == CC_NAME && m_listCodeFont.GetSafeHandle()) ? &m_listCodeFont : &m_listFont;
		if (f->GetSafeHandle())
			::SelectObject(cd->nmcd.hdc, f->GetSafeHandle());
		cd->clrText = kTextColor;
		*pResult = CDRF_NEWFONT;
		return;
	}
	case CDDS_ITEMPOSTPAINT:
	{
		if (row < 0 || row >= static_cast<int>(m_catRows.size()))
			return;
		CRect ic;
		if (!m_listCat.GetSubItemRect(row, 0, LVIR_ICON, ic) || ic.IsRectEmpty())
			return;
		const CatRow& r = m_catRows[row];
		const bool isLabel = (r.kind == CAT_LABEL);
		const int n = isLabel ? -1 : m_lib.FindNamed(LIST_STUDIO, r.value);
		const int ln = isLabel ? m_lib.FindLabel(r.value) : -1;
		Gdiplus::Bitmap* logo = (n >= 0) ? GetStudioLogo(m_lib.studios[n].image)
			: ((ln >= 0) ? GetStudioLogo(m_lib.labelInfos[ln].image) : nullptr);
		const COLORREF back = isLabel ? TCOL(TC_LABELCARD) : StudioLevelBack(r.value);
		CDC* dc = CDC::FromHandle(cd->nmcd.hdc);
		const int saved = dc->SaveDC();
		dc->IntersectClipRect(ic);   // 열 폭을 줄여도 옆 칸을 덮지 않게
		const int h = (std::min)(m_catLogoH, static_cast<int>(ic.Height()) - 2);
		const CRect box(ic.left + DX(3), ic.top + (ic.Height() - h) / 2, ic.left + DX(3) + m_catLogoW, ic.top + (ic.Height() - h) / 2 + h);
		{
			CBrush br(back);
			CPen pen(PS_SOLID, 1, back);
			CBrush* ob = dc->SelectObject(&br);
			CPen* op = dc->SelectObject(&pen);
			dc->RoundRect(box, CPoint(DX(4), DX(4)));
			dc->SelectObject(ob);
			dc->SelectObject(op);
		}
		CRect area = box;
		area.DeflateRect(DX(4), DX(3));
		if (logo && logo->GetWidth() > 0 && logo->GetHeight() > 0 && area.Width() > 0 && area.Height() > 0)
		{
			const double lw = logo->GetWidth(), lh = logo->GetHeight();
			const double scale = (std::min)(area.Width() / lw, area.Height() / lh);
			const int w = (std::max)(1, static_cast<int>(lw * scale));
			const int hh = (std::max)(1, static_cast<int>(lh * scale));
			Gdiplus::Graphics g(dc->GetSafeHdc());
			g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
			g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
			g.DrawImage(logo, area.left + (area.Width() - w) / 2, area.top + (area.Height() - hh) / 2, w, hh);
		}
		else
			DrawCameraIcon(dc, area, RGB(255, 255, 255));
		dc->RestoreDC(saved);
		return;
	}
	default:
		return;
	}
}

void CRuliTissueDlg::DrawShotCard(CDC* dc, int i, const CRect& rc, bool hot)
{
	// 스크린샷 한 칸: 비율 유지해서 가운데 (칸 크기로 한 번 축소해 보관), 마우스 오버 = 테두리
	dc->FillSolidRect(rc, kThumbBackColor);
	if (i < 0 || i >= static_cast<int>(m_shotFiles.size()))
		return;
	CString key;
	key.Format(L"%s|%d|%d", static_cast<LPCWSTR>(m_shotFiles[i]), rc.Width(), rc.Height());
	auto it = m_shotThumbs.find(key);
	if (it == m_shotThumbs.end())
	{
		std::unique_ptr<CBitmap> bmp;
		CImage img;
		if (LoadImageFileSfw(img, m_shotFiles[i]) && !img.IsNull() && img.GetWidth() > 0 && img.GetHeight() > 0)   // SFW: 모자이크
		{
			const double scale = (std::min)(static_cast<double>(rc.Width()) / img.GetWidth(), static_cast<double>(rc.Height()) / img.GetHeight());
			const int w = (std::max)(1, static_cast<int>(img.GetWidth() * scale + 0.5));
			const int h = (std::max)(1, static_cast<int>(img.GetHeight() * scale + 0.5));
			CDC mem;
			mem.CreateCompatibleDC(dc);
			bmp = std::make_unique<CBitmap>();
			bmp->CreateCompatibleBitmap(dc, rc.Width(), rc.Height());
			CBitmap* old = mem.SelectObject(bmp.get());
			mem.FillSolidRect(0, 0, rc.Width(), rc.Height(), kThumbBackColor);
			mem.SetStretchBltMode(HALFTONE);
			::SetBrushOrgEx(mem.GetSafeHdc(), 0, 0, nullptr);
			img.Draw(mem.GetSafeHdc(), CRect(CPoint((rc.Width() - w) / 2, (rc.Height() - h) / 2), CSize(w, h)));
			mem.SelectObject(old);
		}
		it = m_shotThumbs.emplace(key, std::move(bmp)).first;
	}
	if (it->second)
	{
		CDC mem;
		mem.CreateCompatibleDC(dc);
		CBitmap* old = mem.SelectObject(it->second.get());
		dc->BitBlt(rc.left, rc.top, rc.Width(), rc.Height(), &mem, 0, 0, SRCCOPY);
		mem.SelectObject(old);
	}
	else
	{
		dc->SetBkMode(TRANSPARENT);
		dc->SetTextColor(kCardSub);
		CFont* of = dc->SelectObject(GetFont());
		CRect tr = rc;
		TextFB::DrawFmt(dc, L"읽을 수 없음", tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		dc->SelectObject(of);
	}
	if (hot)
	{
		CBrush br(TCOL(TC_LIGHT));
		dc->FrameRect(rc, &br);
	}
}

void CRuliTissueDlg::DrawStripCard(CDC* dc, int i, const CRect& rc, bool hot)
{
	if (i < 0 || i >= static_cast<int>(m_stripActors.size()))
		return;
	DrawStripCardFor(dc, m_stripActors[i], rc, hot);
}

void CRuliTissueDlg::DrawStripCardFor(CDC* dc, int idx, const CRect& rc, bool hot, bool stripHeartHot)
{
	if (idx < 0 || idx >= static_cast<int>(m_lib.actors.size()))
		return;
	const ActorInfo& a = m_lib.actors[idx];
	const int radius = DX(4);

	// 카드 배경 (둥근 모서리)
	{
		CBrush br(kCardBack);
		CPen pen(PS_SOLID, 1, kCardBack);
		CBrush* ob = dc->SelectObject(&br);
		CPen* op = dc->SelectObject(&pen);
		dc->RoundRect(rc, CPoint(radius, radius));
		dc->SelectObject(ob);
		dc->SelectObject(op);
	}

	// 사진 (3:4, 위쪽 모서리만 둥글게)
	const CRect img(rc.left, rc.top, rc.right, rc.top + rc.Width() * 4 / 3);
	{
		CRgn clip;
		clip.CreateRoundRectRgn(rc.left, rc.top, rc.right + 1, rc.bottom + 1, radius, radius);
		dc->SelectClipRgn(&clip);
		dc->IntersectClipRect(img);
		if (CBitmap* bmp = GetActorPortrait(idx, img.Width(), img.Height()))
		{
			CDC mem;
			mem.CreateCompatibleDC(dc);
			CBitmap* old = mem.SelectObject(bmp);
			dc->BitBlt(img.left, img.top, img.Width(), img.Height(), &mem, 0, 0, SRCCOPY);
			mem.SelectObject(old);
		}
		else
		{
			dc->FillSolidRect(img, kCardImage);
			DrawDefaultActorImage(dc, img, a);
		}
		dc->SelectClipRgn(nullptr);
	}

	// 별점 리본 (왼쪽 위) / 즐겨찾기 하트 (오른쪽 위, 지정된 경우만)
	DrawRatingRibbon(dc, rc, img, radius, a.rating, GetFont());
	// 국기: 사진 오른쪽 아래 (배우 탭 카드와 같게)
	{
		const int flag = CCountryCombo::FindCountry(a.nationality);
		if (flag >= 0)
		{
			const int fp = (std::max)(3, m_cardPad / 2);
			CCountryCombo::DrawFlag(dc, flag, img.right - fp - CCountryCombo::kFlagW, img.bottom - fp - CCountryCombo::kFlagH);
		}
	}
	{
		// 즐겨찾기 하트: 지정 = 빨간 하트, 하트 자리에 마우스 오버 = 반투명 회색 하트 (누르면 전환)
		const CRect heart = StripHeartRect(rc);
		if (a.favorite)
			DrawHeart(dc, heart, RGB(0xF2, 0x5C, 0x54), 255, true);
		else if (hot && stripHeartHot && m_actorStrip.HotPart() == 1)
			DrawHeart(dc, heart, RGB(0xC8, 0xCC, 0xD0), 170, true);
	}

	// 이름 3줄: 첫 줄 = 괄호 앞 이름(굵게), 둘째·셋째 줄 = 괄호 안 이름 (쉼표마다 줄을 나눔, 없으면 나이)
	CString mainName = a.name, subName;
	{
		int po = a.name.Find(L'(');
		if (po < 0) po = a.name.Find(L'\xFF08');
		if (po > 0)
		{
			int pc = a.name.ReverseFind(L')');
			const int pcW = a.name.ReverseFind(L'\xFF09');
			if (pcW > pc) pc = pcW;
			if (pc < po) pc = a.name.GetLength();
			CString inner = a.name.Mid(po + 1, pc - po - 1);
			inner.Trim();
			CString left = a.name.Left(po);
			left.Trim();
			if (!left.IsEmpty() && !inner.IsEmpty())
			{
				mainName = left;
				subName = inner;
			}
		}
	}
	if (subName.IsEmpty())
	{
		const int age = CVideoLibrary::CalcAge(a.birth);
		if (age >= 0)
			subName.Format(L"%d 살", age);
	}

	CFont* oldFont = dc->SelectObject(&m_cardNameFont);
	dc->SetBkMode(TRANSPARENT);
	const int x = rc.left + DX(3), right = rc.right - DX(3);
	int y = img.bottom + m_cardPad / 2;
	{
		// 성별 기호(♀ 분홍 / ♂ 파랑) + 이름을 한 덩어리로 가운데 정렬
		CString sym;
		COLORREF symColor = kTextColor;
		GenderSymbol(a.gender, sym, symColor);   // ♀ ♂ ⚧ ⚥ ⚲
		int symW = 0;
		if (!sym.IsEmpty())
		{
			dc->SelectObject(&m_cardSymbolFont);
			symW = TextFB::Width(dc, sym) + DX(2);
			dc->SelectObject(&m_cardNameFont);
		}
		const int avail = right - x;
		const int nameW = (std::min)(TextFB::Width(dc, mainName), (std::max)(10, avail - symW));
		const int startX = x + (std::max)(0, (avail - symW - nameW) / 2);
		if (!sym.IsEmpty())
		{
			dc->SelectObject(&m_cardSymbolFont);
			dc->SetTextColor(symColor);
			CRect sr(startX, y, startX + symW, y + m_cardLineB);
			TextFB::Draw(dc, sym, sr, DT_LEFT, false);
			dc->SelectObject(&m_cardNameFont);
		}
		dc->SetTextColor(kTextColor);
		TextFB::Draw(dc, mainName, CRect(startX + symW, y, (std::min)(right, startX + symW + nameW + 1), y + m_cardLineB), DT_LEFT, true);
	}
	y += m_cardLineB;
	if (!subName.IsEmpty())
	{
		// 괄호 안에 쉼표가 있으면 나눠서 줄마다 (최대 2줄, 남는 것은 셋째 줄에 이어서)
		std::vector<CString> parts;
		{
			CString t = subName;
			t.Replace(L'\xFF0C', L',');   // 전각 ，
			t.Replace(L'\x3001', L',');   // 、
			int start = 0;
			for (;;)
			{
				const int comma = t.Find(L',', start);
				CString part = (comma < 0) ? t.Mid(start) : t.Mid(start, comma - start);
				part.Trim();
				if (!part.IsEmpty())
					parts.push_back(part);
				if (comma < 0)
					break;
				start = comma + 1;
			}
		}
		if (parts.size() > 2)
		{
			for (size_t k = 2; k < parts.size(); ++k)
				parts[1] += L", " + parts[k];
			parts.resize(2);
		}
		dc->SelectObject(GetFont());
		dc->SetTextColor(kCardSub);
		for (const CString& part : parts)
		{
			TextFB::Draw(dc, part, CRect(x, y, right, y + m_cardLine), DT_CENTER, true);
			y += m_cardLine;
		}
	}

	// 맨 아래: 구분선 + 제작 당시 나이 (발매일 - 생년월일) - 제작사 탭 상세의 출연 배우 카드는 없음
	if (StripShowsAge())
	{
		const int lineY = rc.bottom - m_cardPad / 2 - m_cardLine - m_cardPad / 2 - 1;
		dc->FillSolidRect(rc.left, lineY, rc.Width(), 1, kCardLine);
		int age = -1;
		SYSTEMTIME rel = {};
		int by = 0, bm = 0, bd = 0;
		const bool hasRelease = (m_curItem >= 0 && m_dateRelease.GetSafeHwnd() && m_dateRelease.GetTime(&rel) == GDT_VALID);
		if (hasRelease && !a.birth.IsEmpty() && swscanf_s(a.birth, L"%d-%d-%d", &by, &bm, &bd) == 3 && by > 0)
		{
			age = rel.wYear - by;
			if (rel.wMonth < bm || (rel.wMonth == bm && rel.wDay < bd))
				--age;   // 발매일에 아직 생일 전
			if (age < 0 || age >= 150)
				age = -1;
		}
		CString text;
		if (age >= 0)
			text.Format(L"제작 당시 나이 %d살", age);
		else
			text = L"제작 당시 나이 -";
		dc->SelectObject(GetFont());
		dc->SetTextColor(age >= 0 ? kCardIcon : kCardSub);
		const int ty = lineY + 1 + m_cardPad / 2;
		TextFB::Draw(dc, text, CRect(rc.left + DX(3), ty, rc.right - DX(3), ty + m_cardLine), DT_CENTER, true);
	}
	dc->SelectObject(oldFont);

	// 마우스 오버: 파란 테두리
	if (hot)
	{
		CPen pen(PS_SOLID, 2, kButtonColor);
		CPen* op = dc->SelectObject(&pen);
		CBrush* ob = static_cast<CBrush*>(dc->SelectStockObject(NULL_BRUSH));
		CRect sr = rc;
		sr.DeflateRect(1, 1);
		dc->RoundRect(sr, CPoint(radius, radius));
		dc->SelectObject(op);
		dc->SelectObject(ob);
	}
}

CRect CRuliTissueDlg::StripHeartRect(const CRect& card)
{
	const int size = (std::max)(12, card.Width() * 20 / 100);
	const int pad = (std::max)(3, DX(3));
	return CRect(card.right - pad - size, card.top + pad, card.right - pad, card.top + pad + size);
}
