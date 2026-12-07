#pragma once

// 컬렉션 편집 창: 제목 · 커버 이미지 · 메모 (새 컬렉션도 이 창)
//  RuliTissueDlgShared.h 를 통해 포함 (포함 파일 · 도우미는 그쪽에서) - 메인 창(RuliTissueDlg*.cpp)에서만 씀

class CCollectionEditDlg : public CDialogEx
{
public:
	CCollectionEditDlg(CWnd* parent, const CString& caption) : CDialogEx(IDD_COLLECTION_EDIT, parent), m_caption(caption) {}
	CString m_title, m_memo, m_image;      // 열 때 값 → 확인 시 결과 (m_image: 고른 이미지 파일, 비우면 대표 영상 커버)
	std::function<bool(const CString&)> m_titleTaken;   // 같은 제목의 다른 컬렉션이 있으면 true

protected:
	CString m_caption;
	CImagePreview m_cover;
	CDarkDialogTheme m_theme;
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
	{
		if (HBRUSH br = m_theme.CtlColor(pDC, pWnd, nCtlColor))
			return br;
		return CDialogEx::OnCtlColor(pDC, pWnd, nCtlColor);
	}
	void ShowCover()
	{
		if (!m_image.IsEmpty() && ::PathFileExistsW(m_image))
			m_cover.SetImageFile(m_image);
		else
			m_cover.SetPlaceholder(L"커버 없음\n\n(대표 영상 커버를 사용)");
	}
	afx_msg void OnPick()
	{
		CFileDialog dlg(TRUE, nullptr, nullptr, OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,
			L"이미지 파일 (*.jpg;*.jpeg;*.png;*.webp;*.bmp;*.gif;*.tif;*.tiff;*.svg)|*.jpg;*.jpeg;*.png;*.webp;*.bmp;*.gif;*.tif;*.tiff;*.svg|모든 파일 (*.*)|*.*||", this);
		if (dlg.DoModal() != IDOK)
			return;
		m_image = dlg.GetPathName();
		ShowCover();
	}
	afx_msg void OnClear()
	{
		m_image.Empty();
		ShowCover();
	}
	DECLARE_MESSAGE_MAP()

	virtual BOOL OnInitDialog()
	{
		CDialogEx::OnInitDialog();
		m_theme.Apply(this);
		m_cover.SubclassDlgItem(IDC_COL_COVER, this);
		m_cover.SetBackColor(TCOL(TC_PREVIEW));
		m_cover.m_onDblClick = [this]() { OnPick(); };   // 커버 더블클릭 = 이미지 선택
		SetWindowText(m_caption);
		SetDlgItemText(IDC_COL_TITLE, m_title);
		CString memo = m_memo;
		memo.Replace(L"\r\n", L"\n");
		memo.Replace(L"\n", L"\r\n");
		SetDlgItemText(IDC_COL_MEMO, memo);
		ShowCover();
		CEdit* title = static_cast<CEdit*>(GetDlgItem(IDC_COL_TITLE));
		title->SetFocus();
		title->SetSel(0, -1);
		return FALSE;
	}
	virtual void OnOK()
	{
		CString title;
		GetDlgItemText(IDC_COL_TITLE, title);
		title.Trim();
		CVideoLibrary::RemoveListCommas(title);   // 구분 쉼표는 제목에 쓸 수 없음
		title.Trim();
		if (title.IsEmpty())
		{
			AfxMessageBox(L"제목을 입력하세요.", MB_ICONINFORMATION);
			GetDlgItem(IDC_COL_TITLE)->SetFocus();
			return;
		}
		if (m_titleTaken && m_titleTaken(title))
		{
			AfxMessageBox(L"같은 제목의 컬렉션이 이미 있습니다.", MB_ICONINFORMATION);
			GetDlgItem(IDC_COL_TITLE)->SetFocus();
			return;
		}
		m_title = title;
		GetDlgItemText(IDC_COL_MEMO, m_memo);
		m_memo.Replace(L"\r\n", L"\n");
		m_memo.TrimRight();
		CDialogEx::OnOK();
	}
};
