#pragma once

#include "DarkTheme.h"
#include "Resource.h"
#include "VideoLibrary.h"

// ---------------------------------------------------------------------------
// 등록 폴더 확인 · 스캔 진행 창 (모달) - IDD_SCAN_PROGRESS
//  - 일은 백그라운드 스레드가 하고, 이 창은 LibScanProgress 를 0.1초마다 읽어 지금 단계 · 폴더 / 파일 · 개수를 보여 줌
//  - 일이 끝나면(done) 저절로 닫힘
//  - [건너뛰기] / [중단] · 닫기(X) · Esc: prog.cancel 을 켜고, 스레드가 멈출 때까지 기다렸다 닫힘
//    (절전 중인 디스크처럼 응답을 기다리는 중이면 그 응답이 온 뒤에 멈춤)
//  - 한 곳(같은 폴더 / 파일)에서 1.5초 넘게 머물면 "응답 기다리는 중" 안내
class CScanProgressDlg : public CDialogEx
{
public:
	enum Kind { kStartup, kRefresh };   // 프로그램 시작 때 파일 확인 · [새로고침]
	CScanProgressDlg(LibScanProgress& prog, const std::atomic<bool>& done, Kind kind, CWnd* pParent = nullptr);

	enum { IDD = IDD_SCAN_PROGRESS };

protected:
	virtual BOOL OnInitDialog();
	virtual void OnOK() {}      // Enter 로 닫히지 않게
	virtual void OnCancel();    // 닫기(X) · Esc = [건너뛰기]

	LibScanProgress&         m_prog;
	const std::atomic<bool>& m_done;
	Kind                     m_kind;
	CDarkDialogTheme         m_theme;
	bool                     m_marquee = false;
	int                      m_barMax = -1;

	void Update();
	void SetMarquee(bool on);
	void SetBar(int pos, int total);
	void SetText(UINT id, const CString& text);   // 바뀔 때만 (깜빡임 줄임)

	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnBnClickedSkip();
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
	DECLARE_MESSAGE_MAP()
};
