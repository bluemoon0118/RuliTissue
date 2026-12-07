#pragma once

// 간단한 입력 창 (이름 변경 · 새 이름 · 스크린샷 장수 등) - IDD_INPUT
//  RuliTissueDlgShared.h 를 통해 포함 (포함 파일 · 도우미는 그쪽에서) - 메인 창(RuliTissueDlg*.cpp)에서만 씀

class CInputDlg : public CDialogEx
{
public:
	CInputDlg(const CString& value, CWnd* parent, const CString& caption = CString(), const CString& prompt = CString())
		: CDialogEx(IDD_INPUT, parent), m_value(value), m_caption(caption), m_prompt(prompt) {}
	CString m_value;
	CString m_caption, m_prompt;   // 비어 있으면 rc 의 "이름 변경" / "새 파일 이름"

protected:
	CDarkDialogTheme m_theme;   // 메인 창과 같은 어두운 색상
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
	{
		if (HBRUSH br = m_theme.CtlColor(pDC, pWnd, nCtlColor))
			return br;
		return CDialogEx::OnCtlColor(pDC, pWnd, nCtlColor);
	}
	DECLARE_MESSAGE_MAP()

	virtual BOOL OnInitDialog()
	{
		CDialogEx::OnInitDialog();
		m_theme.Apply(this);
		CEdit* edit = static_cast<CEdit*>(GetDlgItem(IDC_INPUT_EDIT));
		edit->SetWindowText(m_value);
		if (!m_caption.IsEmpty()) SetWindowText(m_caption);
		if (!m_prompt.IsEmpty()) SetDlgItemText(IDC_INPUT_PROMPT, m_prompt);
		edit->SetFocus();
		if (!m_prompt.IsEmpty())
		{
			edit->SetSel(0, -1);   // 일반 입력: 전체 선택
			return FALSE;
		}
		// 확장자 앞까지만 선택
		const int ext = static_cast<int>(::PathFindExtensionW(m_value) - static_cast<LPCWSTR>(m_value));
		edit->SetSel(0, ext);
		return FALSE;
	}
	virtual void OnOK()
	{
		GetDlgItemText(IDC_INPUT_EDIT, m_value);
		CDialogEx::OnOK();
	}
};
