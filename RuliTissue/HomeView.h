#pragma once

#include <functional>
#include <vector>
#include <memory>
#include "PreviewVideo.h"   // CPreviewPlayer (배너 미리보기 영상)
#include "ActorStrip.h"     // CCardPopup (패키지 모양 카드 마우스 오버 팝업)

// 홈 화면 설정 (설정 창 [홈] 탭 ↔ 메인 창 BuildHomeData)
//  - 레지스트리 Settings\HomeRows = 카드 줄 순서 "resume,recent,!random" (! = 숨김, 목록에 없는 새 줄은 맨 뒤에 켜진 채로)
//  - Settings\HomeHero (오늘의 추천 배너) · HomeStats (한눈에 보기) = 1 / 0, HomeCards = 줄마다 카드 수 (5 ~ 100)
//  - 새 콘텐츠(카드 줄)를 더할 때: kRowDefs 에 한 줄 + BuildHomeData 에 그 키의 줄 만들기
namespace HomeConfig
{
	struct RowDef
	{
		const wchar_t* key;    // 레지스트리 · 코드에서 쓰는 이름 (바꾸지 않음)
		const wchar_t* name;   // 설정 창 목록 이름
		const wchar_t* desc;   // 설정 창 설명
	};
	struct RowSetting { CString key; bool on = true; };

	int           Count();
	const RowDef& Def(int i);
	int           Find(const CString& key);            // 없으면 -1
	std::vector<RowSetting> DefaultRows();             // 기본 순서 · 모두 켬
	std::vector<RowSetting> LoadRows();
	void          SaveRows(const std::vector<RowSetting>& rows);
	bool          Hero();
	int           HeroStyle();                         // 배너 모양: 0 = 기본 (왼쪽 글자 · 오른쪽 커버), 1 = 큰 이미지 (폭 가득 · 아래 설명) - Settings\HomeHeroStyle
	void          SetHeroStyle(int style);
	bool          HeroPreview();                       // 배너 커버 자리에 미리보기 영상 재생 (만들어 둔 것이 있을 때) - Settings\HomeHeroPreview
	void          SetHeroPreview(bool on);
	int           RowStyle();                          // 카드 줄 모양: 0 = 가로 카드 (커버 + 글자 3줄), 1 = 패키지 (세로 커버만, 마우스를 올리면 카드 팝업) - Settings\HomeRowStyle
	void          SetRowStyle(int style);
	bool          HeroSound();                         // 배너 미리보기 소리 켬 (배너 오른쪽 위 뮤트 버튼 - 기본 끔) - Settings\HomeHeroSound
	void          SetHeroSound(bool on);
	bool          PopupSound();                        // 패키지 모양 팝업 카드 미리보기 소리 켬 (팝업 커버 오른쪽 위 뮤트 버튼 - 기본 끔) - Settings\HomePopupSound
	void          SetPopupSound(bool on);
	bool          HeroOverlay();                       // 큰 이미지 배너: 설명을 이미지 위에 겹쳐 표시 - Settings\HomeHeroOverlay
	void          SetHeroOverlay(bool on);
	bool          Stats();
	int           Cards();
	void          SetHero(bool on);
	void          SetStats(bool on);
	void          SetCards(int n);
	const int kCardsMin = 5, kCardsMax = 100, kCardsDefault = 30;
}

// 홈 탭 (넷플릭스 홈처럼)
//  - 맨 위: 오늘의 추천 배너 (왼쪽 제목 · 정보 · [재생] [영상 상세] [다른 추천], 오른쪽 커버)
//  - 가운데: 영상 카드 줄 (이어 보기 · 최근 추가 · 즐겨찾기 배우 신작 …) - 줄마다 가로로 넘김 (‹ › 버튼, Shift + 휠, 가로 휠)
//  - 맨 아래: 한눈에 보기 (작은 현황 카드 4개)
//  - 카드 클릭 = 고르기, 더블클릭 · Enter = 재생, 오른쪽 클릭 = 메뉴, F5 = 새로 고침
//  - 커버는 주인이 그림 (m_onDrawCover - 영상 카드와 같은 커버 캐시), 세로 스크롤바는 주인이 직접 그린 스크롤바를 겹쳐 놓음
// 홈 배너 글자 덧창 (큰 이미지 배너 + 설명 겹쳐 표시): 반투명 레이어 팝업 (픽셀마다 알파 - UpdateLayeredWindow)
//  - 내용은 CHomeView 가 32비트 비트맵에 그려 넘김 (이미지 아래쪽 어두운 띠 + 글자 · 버튼), 마우스는 통과 (클릭 · 더블클릭은 홈 화면이 받음)
//  - 미리보기 영상(자식 창) 위에도 보이도록 별도 창 (주 창에 딸림, 활성화하지 않음)
class CHomeOverlay : public CWnd
{
public:
	bool EnsureCreated(CWnd* owner);
	void Present(HDC src, const CPoint& screenPos, const CSize& size, const CPoint& srcPos);
	void HideOverlay();

protected:
	afx_msg LRESULT OnNcHitTest(CPoint) { return HTTRANSPARENT; }
	afx_msg int OnMouseActivate(CWnd*, UINT, UINT) { return MA_NOACTIVATE; }
	DECLARE_MESSAGE_MAP()
};

class CHomeView : public CWnd
{
public:
	~CHomeView() override;
	struct Card
	{
		int     item = -1;       // 주인의 영상 번호 (m_lib.items)
		CString code;            // 굵은 첫 줄 (품번, 없으면 제목)
		CString title;           // 제목 (패키지 모양 팝업 카드)
		CString release;         // 발매일 (팝업 카드)
		CString studio;          // 제작사 (팝업 카드)
		CString actors;          // 둘째 줄 (배우)
		int     rating = 0;      // 별점 0 ~ 10 (반 별 단위)
		int     plays = 0;       // 재생 횟수
		CString extra;           // 셋째 줄 오른쪽 (남은 시간 · 추가일 · 발매일 …)
		CString badge;           // 커버 왼쪽 위 표시 (NEW …, 비우면 없음)
		double  progress = -1.0; // 커버 아래 진행 막대 0 ~ 1 (-1 = 없음, 이어 보기)
		std::vector<int> parts;  // 분할 영상: 파트들 (순번 순, item = 첫 파트 - 2개 이상일 때만, 패키지 모양 팝업 카드의 파트 칸)
	};
	struct Row
	{
		CString title;           // 줄 제목
		CString hint;            // 제목 오른쪽 회색 설명
		std::vector<Card> cards;
		int     scrollX = 0;     // 가로 스크롤 위치 (픽셀)
		// 부드럽게 넘기기 (‹ › 버튼 · Shift + 휠 · 가로 휠): from → to 를 0.3초 동안
		bool    anim = false;
		int     animFrom = 0, animTo = 0;
		double  animT0 = 0;
	};
	struct Hero
	{
		int     item = -1;       // -1 = 배너 없음
		CString label;           // 위 작은 글자 ("오늘의 추천")
		CString title;           // 큰 제목
		CString meta;            // 품번 · 제작사 · 발매일
		int     rating = 0;
		CString actors;          // 배우: 한 명에 한 줄 ('\n' 으로 나눔, kHeroActorLines 줄까지 - 넘으면 마지막 줄 "외 N명")
		CString reason;          // 회색 설명 (왜 골랐는지)
	};
	// 배너 배우 줄 수 최대 - 배너 크기는 그대로 (배우 줄이 늘면 아래쪽(버튼 위)은 그대로 두고 글자를 위로 올림)
	static const int kHeroActorLines = 5;
	struct Stat { CString label, value, sub; };

	enum CoverMode { COVER_FIT = 0, COVER_FILL = 1, COVER_PORTRAIT = 2 };
	// 커버 그리기 (영역 크기 그대로): FIT = 비율 유지 · 전체가 들어가게, FILL = 비율 유지 · 영역을 가득 채우게 넘치는 쪽을 자름 (큰 이미지 배너),
	//  PORTRAIT = 세로 커버 (세로 커버 파일, 없으면 가로 커버의 오른쪽 절반 = 앞표지 - 영상 [패키지] 보기와 같음)
	std::function<void(CDC*, int item, const CRect&, int mode)> m_onDrawCover;
	std::function<void(int item)> m_onPlay;                // 카드 더블클릭 · Enter · 배너 [재생] · 배너 커버 더블클릭
	std::function<void(int item)> m_onDetail;              // 배너 [영상 상세]
	std::function<void()> m_onNextHero;                    // 배너 [다른 추천]
	std::function<void(int item, CPoint screen)> m_onContext;   // 카드 · 배너 커버 오른쪽 클릭 (item -1 = 빈 곳)
	std::function<void()> m_onRefresh;                     // F5
	// 그 영상의 해상도 마크 (영상 카드와 같은 [1080p|FHD]): res = "1080p" · "4K" 등, grade = "SD" / "HD" / "FHD" / "QHD" / "UHD" - 없거나 읽는 중이면 false
	//  (읽는 중이면 주인이 다 읽은 뒤 HeroInfoChanged 를 부름)
	std::function<bool(int item, CString& res, CString& grade)> m_onResMark;
	// 그 영상의 검열 정보 (영상 카드와 같은 색 사각형 + 이름) - 해당없음이면 false
	std::function<bool(int item, CString& name, COLORREF& color)> m_onCensorMark;
	std::function<Gdiplus::Bitmap*(int item)> m_onStudioLogo;   // 그 영상의 레이블 · 제작사 이미지 (배너 버튼 오른쪽, 없으면 nullptr - 주인 캐시)
	std::function<CString(int item)> m_onPreviewFile;      // 그 영상의 미리보기 파일 (없으면 빈 문자열) - 패키지 모양 팝업 카드 커버 자리에 재생
	// 패키지 모양 팝업 카드를 주인이 그림 (영상 [패키지] 팝업과 같은 카드): 크기 · 커버 높이 (false = 홈이 그리는 기본 카드), 그리기
	std::function<bool(CSize& size, int& coverH)> m_onPopupMetrics;
	std::function<void(CDC*, int item, const std::vector<int>& parts, const CRect&, bool selected)> m_onDrawPopupCard;   // item = 고른 파트, parts = 분할 영상 파트들 (재생 시간 합)
	std::function<void(CDC*, const CRect&, int n, int hotPart, int selPart)> m_onDrawPartZones;
	// 팝업 미리보기 재생 중 커버 위 표시 (왼쪽 위 별점 리본 등 - 재생 창이 카드 그림을 가리므로 글자 창에 다시 그림, rc = 커버 자리)
	std::function<void(CDC*, int item, const CRect& rc)> m_onDrawPopupCoverOverlay;
	std::function<bool(int item)> m_onPopupReady;   // 팝업 카드 커버가 준비됐나 (없으면 읽기 시작 - 준비되면 팝업을 띄움, 1.5초 넘으면 그냥 띄움)   // 팝업 카드 커버 위 파트 칸 (영상 [패키지] 팝업과 같게)

	bool Create(CWnd* parent, UINT id);
	void SetData(Hero&& hero, std::vector<Row>&& rows, std::vector<Stat>&& stats, bool resetScroll);
	void SetHero(Hero&& hero);
	void SetHeroStyle(int style);    // 0 = 기본 (왼쪽 글자 · 오른쪽 커버), 1 = 큰 이미지 (폭 가득 · 아래 설명)
	// 배너 미리보기 영상: 커버 자리에 소리 없이 반복 재생 (빈 문자열 = 끔, 커버가 화면 밖으로 나가면 멈추고 다시 보이면 처음부터)
	void SetHeroOverlay(bool on);    // 큰 이미지 배너: 설명을 이미지 위에 겹쳐 표시 (아래 설명 줄 없음)
	void SetRowStyle(int style);     // 카드 줄 모양: 0 = 가로 카드, 1 = 패키지 (세로 커버 + 마우스 오버 팝업 카드)
	void SetHeroPreview(const CString& file);
	void StopHeroPreview();
	void UpdateHeroPreview();        // 자리 맞추기 · 시작 / 멈춤 (보일 때 · 스크롤 · 크기 바뀜)
	void InvalidateItem(int item);   // 그 영상의 커버 자리만 다시 그림 (커버가 늦게 도착)
	void HeroInfoChanged();          // 배너 글자(해상도 마크 등)를 다시 그림 (겹쳐 표시 글자도 새로)
	void OwnerMoved();               // 주 창이 움직임 → 겹쳐 표시 글자 · 뮤트 버튼(따로 뜬 창)을 바로 따라 옮김 (타이머를 기다리지 않음)
	void ScrollToTop();
	int  SelectedItem() const;       // 고른 카드의 영상 (-1 = 없음)
	// 패키지 모양 팝업 카드 (주인이 집계 마우스 오버 · 출연 배우 / 태그 팝업을 붙임)
	CWnd* PopupWindow() { return m_popup.GetSafeHwnd() ? &m_popup : nullptr; }
	int   PopupItem() const;         // 보이는 팝업 카드의 영상 (안 보이거나 나타나는 중이면 -1)

protected:
	enum HitKind { HIT_NONE = 0, HIT_CARD, HIT_LEFT, HIT_RIGHT, HIT_PLAY, HIT_DETAIL, HIT_NEXT, HIT_HEROCOVER, HIT_MUTE };
	struct Hit
	{
		int kind = HIT_NONE, row = -1, idx = -1;
		bool operator==(const Hit& o) const { return kind == o.kind && row == o.row && idx == o.idx; }
		bool operator!=(const Hit& o) const { return !(*this == o); }
	};

	Hero              m_hero;
	int               m_heroStyle = 0;
	CPreviewPlayer    m_heroPlayer;   // 배너 커버 자리의 미리보기 재생 창 (자식 창, 마우스는 통과)
	CString           m_heroPreview;  // 그 파일 (비우면 재생 안 함)
	// 배너 미리보기 뮤트 버튼: 커버 오른쪽 위 동그란 버튼 (미리보기 재생 중일 때만, 영상 위에도 보이는 글자 창 - 클릭은 홈 화면이 받음)
	bool              m_heroSound = false;   // 소리 켬 (HomeConfig::HeroSound)
	CHomeOverlay      m_muteOv;              // 반투명 레이어 창 (픽셀 알파 - 동그라미 · 아이콘 가장자리 부드럽게)
	CRect             m_muteShown;           // 지금 보이는 자리 (화면 좌표)
	int               m_muteSig = -1;        // 지금 그림 (마우스 오버 · 소리 상태) - 바뀔 때만 다시 그림
	CRect             m_muteRc;              // 버튼 자리 (클라이언트 좌표, 비면 없음)
	CRect             MuteRect() const;      // 지금 있어야 할 자리 (미리보기가 없거나 화면 밖이면 빈 사각형)
	void              UpdateMuteButton();    // 보이기 / 숨기기 · 자리 맞추기 (0.15초 타이머 - 주 창 이동 따라감)
	void              PresentMute(CHomeOverlay& ov, CWnd* owner, const CRect& screenRc, bool hot, bool soundOn);   // 뮤트 버튼 그림 (GDI+ 안티앨리어싱 · 반투명 바탕) → 그 창에
	// 패키지 모양 팝업 카드 미리보기 뮤트 버튼 (팝업 커버 오른쪽 위 - 배너와 같은 모양, 소리 상태는 따로)
	bool              m_popSound = false;
	bool              m_popMuteHot = false;
	CHomeOverlay      m_popMuteOv;
	CRect             m_popMuteShown;
	int               m_popMuteSig = -1;
	CRect             PopupMuteRect() const;  // 팝업 클라이언트 좌표 (미리보기 재생 중이 아니면 빈 사각형)
	void              UpdatePopupMute();      // 팝업 뮤트 버튼 보이기 / 숨기기
	void              UpdatePopZones(bool redraw);   // 커버 위 글자 창: 파트 칸(마우스가 올라가면) + 미리보기 재생 중이면 별점 리본
	void              ApplyAudio();           // 배너 · 팝업 소리: 팝업 미리보기가 소리를 내는 동안 배너는 잠시 소리 끔
	int               m_heroTextTop = 0, m_heroTitleH = 0, m_heroReasonH = 0;   // 큰 이미지 배너: 설명 위쪽 · 제목 · 설명 높이 (내용 좌표)
	// 설명 겹쳐 표시 (큰 이미지 배너)
	bool              m_heroOverlay = false;
	CHomeOverlay      m_overlay;
	CRect             m_ovRc;                     // 덧창 영역 (내용 좌표 - 이미지 아래쪽 띠)
	int               m_ovLabelY = 0, m_ovTitleY = 0, m_ovMetaY = 0, m_ovActorsY = 0, m_ovReasonY = 0;   // 줄 위쪽 (내용 좌표)
	int               m_ovX0 = 0, m_ovX1 = 0;     // 글자 좌우
	HBITMAP           m_ovBmp = nullptr;          // 덧창 내용 (32비트, 미리 곱한 알파)
	void*             m_ovBits = nullptr;
	CSize             m_ovBmpSize;
	bool              m_ovDirty = true;           // 내용을 다시 그려야 함
	bool              m_ovShownOk = false;        // 지금 보이는 자리 (아래 셋)가 맞음
	CPoint            m_ovPos, m_ovSrc;
	CSize             m_ovSize;
	bool OverlayMode() const { return m_heroStyle == 1 && m_heroOverlay && m_hero.item >= 0; }
	// 패키지 모양 카드 줄: 카드에 0.25초 마우스를 올리면 가로 카드(커버 + 품번 · 제목 · 배우 · 발매일 · 별점)를 카드 가운데에 겹쳐 띄움
	int               m_rowStyle = 0;
	CCardPopup        m_popup;
	CPreviewPlayer    m_popPlayer;                    // 팝업 카드 커버 자리의 미리보기 (팝업의 자식 창, 마우스는 통과)
	// 분할 영상 (영상 [패키지] 팝업과 같게): 커버를 파트 수만큼 좌우로 나눈 칸 - 올라간 칸의 파트 미리보기, 클릭 = 그 파트 고르기, 더블클릭 = 고른 파트 재생
	CWallOverlay      m_popZones;                     // 커버 위 파트 칸 글자 창 (미리보기 위에도 보임, 팝업에 딸림)
	int               m_popSelPart = -1;              // 고른 파트 (-1 = 첫 파트)
	int               m_popHotPart = -1;              // 마우스가 올라간 파트 칸 (-1 = 없음 / 숨김)
	bool              m_popZonesCover = false;        // 글자 창에 별점 리본(미리보기 재생 중 표시)을 그리는 중
	int               m_popPrevPart = -2;             // 지금 미리보기 중인 파트 (-2 = 없음)
	CPoint            m_popMouse;
	ULONGLONG         m_popMoveTick = 0;
	const Card* PopupCard() const;
	int   PopupPartAt(CPoint popupPt) const;           // 팝업 좌표 → 커버 위 파트 칸 (-1 = 없음 · 분할 아님)
	int   PopupPlayItem(int part) const;               // 그 파트의 영상 (part -1 = 고른 파트, 없으면 첫 파트)
	int               m_popRow = -1, m_popIdx = -1;   // 마우스가 올라간 카드 (팝업 대상)
	ULONGLONG         m_popTick = 0;
	ULONGLONG         m_popRepaint = 0;               // 팝업을 마지막으로 다시 그린 때 (재생 시간 · 해상도를 읽는 중이었으면 다 읽은 뒤 보이게)
	CRect             m_popCardScreen;                // 팝업을 띄운 카드 자리 (화면 좌표 - 스크롤로 움직이면 닫음)
	bool  EnsurePopup();
	CSize PopupSize() const;
	void  CheckPopup();                               // 0.06초 타이머
	void  HidePopup();
	void  DrawPopupCard(CDC* dc, const CRect& rc);
	void  OnPopupMouse(UINT msg, CPoint pt);
	CRect PopupCoverRect() const;                     // 팝업 카드의 커버 자리 (팝업 클라이언트 좌표)
	void  UpdatePopupPreview(CPoint screenPt);        // 커버 위 마우스 → 미리보기 재생 / 멈춤
	void RenderOverlay();
	void DrawOverlayContent(CDC* dc, int offY);
	void UpdateOverlay();                         // 자리 맞추기 · 보이기 / 숨기기 (스크롤 · 크기 · 주 창 이동 - 타이머)
	void HideOverlay();
	std::vector<Row>  m_rows;
	std::vector<Stat> m_stats;
	int  m_scrollY = 0;
	int  m_contentH = 0;
	int  m_selRow = -1, m_selIdx = -1;
	Hit  m_hot;
	bool m_tracking = false;

	// 배치 (내용 좌표 - 세로 스크롤 전)
	int   m_u = 16;                  // 글자 높이 (모든 크기의 기준)
	int   m_pad = 16;                // 좌우 여백
	int   m_cardW = 200, m_coverH = 133, m_cardH = 210, m_cardGap = 12;
	int   m_lineH = 20;
	CRect m_heroRc, m_heroCover, m_btnPlay, m_btnDetail, m_btnNext;
	CRect m_logoRc;                  // 배너 버튼 오른쪽 제작사 이미지 칸 (내용 좌표, 비면 없음)
	// 어두운 로고 흰 그림자: 로고 윤곽(투명도 모양) 그대로의 흰색 그림을 오른쪽 아래 1px 에 (투명한 자리에는 아무것도 안 생김) - 그리는 크기별로 한 번 만들어 둠
	Gdiplus::Bitmap*                 m_glowSrc = nullptr;   // 만든 기준 로고 (주인 캐시의 그림)
	int                              m_glowW = 0, m_glowH = 0;
	bool                             m_glowDark = false;    // 로고가 어두움 → 글로우를 그림
	std::unique_ptr<Gdiplus::Bitmap> m_glow;                // w x h (로고와 같은 크기, 흰색 + 로고 투명도)
	void  EnsureLogoGlow(Gdiplus::Bitmap* logo, int w, int h);
	// 배너 해상도 마크: (x, 줄 위쪽 y) 부터 한 줄 높이 가운데에, maxRight 를 넘으면 안 그림 - 그린 폭 (없으면 0)
	//  face = 테두리 · 오른쪽 칸 · 왼쪽 칸 글자, inner = 등급 글자 (왼쪽 칸은 비워 바탕이 비침, 1px 그림자)
	int   DrawResMark(CDC* dc, int x, int y, int maxRight, COLORREF face, COLORREF inner);
	// 배너 검열 정보: 해상도 마크 오른쪽, 검열 색으로 채운 사각형 + 이름(text 색) + 1px 그림자 - 그린 폭 (없으면 0)
	int   DrawCensorMark(CDC* dc, int x, int y, int maxRight, COLORREF text);
	void  DrawStudioLogo(Gdiplus::Graphics& g, int offY);   // 그 칸 안에 비율 유지 · 왼쪽 맞춤 · 세로 가운데
	std::vector<int> m_rowTop;       // 줄 제목 위쪽
	int   m_titleH = 32;
	int   m_statsTop = 0, m_statsH = 0, m_statCols = 4;

	CFont m_font, m_bold, m_rowFont, m_heroFont, m_small, m_statFont;
	CFont m_ovFont, m_ovBold, m_ovHero;   // 배너 글꼴 (모든 배너 모양 · 설명 겹쳐 표시 · 배너 버튼): 보통 · 굵게 · 제목 글꼴을 3pt 크게
	int   m_ovLineH = 20;                 // 그 줄 높이
	int   m_fontFor = 0;             // 글꼴을 만든 기준 높이 (부모 글꼴이 바뀌면 다시)

	CFont* BaseFont();
	void   EnsureFonts();
	void   Relayout();
	void   UpdateScrollBar();
	void   ScrollTo(int y);
	void   ScrollRow(int row, int x);
	void   AnimateRow(int row, int target);   // 부드럽게 그 위치로 (넘기는 중이면 그 목표에서 이어서)
	int    RowTarget(int row) const;          // 넘기는 중이면 목표, 아니면 지금 위치
	int    RowMaxScroll(int row) const;
	int    VisibleCards() const;
	CRect  CardRect(int row, int idx) const;   // 클라이언트 좌표 (세로 · 가로 스크롤 반영)
	CRect  RowArrow(int row, bool right) const; // 클라이언트 좌표
	int    RowAtY(int clientY) const;          // 그 높이의 카드 줄 (-1 = 없음)
	Hit    HitTest(CPoint pt) const;
	void   SetHot(const Hit& h);
	void   Select(int row, int idx, bool ensureVisible);
	void   EnsureVisible(int row, int idx);
	void   InvalidateHit(const Hit& h);

	void DrawHero(CDC* dc, const CRect& client);
	void DrawHeroWide(CDC* dc, const CRect& client);   // 큰 이미지 배너
	void DrawRow(CDC* dc, int row, const CRect& client);
	void DrawCard(CDC* dc, int row, int idx, const CRect& rc);
	void DrawCoverStars(CDC* dc, const CRect& cover, int rating, int bottomInset);   // 패키지 카드 커버 왼쪽 아래 별점 칩 (별 하나 + 점수, bottomInset = 아래 진행 막대 높이)
	void DrawStats(CDC* dc, const CRect& client);
	void DrawButton(CDC* dc, const CRect& rc, const CString& text, bool primary, bool hot, bool playIcon);
	void DrawArrow(CDC* dc, const CRect& rc, bool right, bool enabled, bool hot);

	afx_msg void OnPaint();
	afx_msg BOOL OnEraseBkgnd(CDC*) { return TRUE; }
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
	afx_msg void OnMouseHWheel(UINT nFlags, short zDelta, CPoint pt);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
	afx_msg void OnRButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg LRESULT OnMouseLeave(WPARAM, LPARAM);
	afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg UINT OnGetDlgCode() { return DLGC_WANTARROWS | DLGC_WANTCHARS | DLGC_WANTALLKEYS; }
	afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);
	afx_msg LRESULT OnDarkScrollSetPos(WPARAM wParam, LPARAM lParam);
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnDestroy();
	DECLARE_MESSAGE_MAP()
};
