#pragma once

// RuliTissueDlg*.cpp 공용: 포함 파일 · 파일 안 도우미 (메인 창 클래스를 주제별 .cpp 로 나눠 쓰므로 함께 쓰는 것을 여기로)
//  - 도우미는 익명 namespace (파일마다 따로 - 예전과 같은 동작), pch.h 다음에 포함
#include "RuliTissue.h"
#include "RuliTissueDlg.h"
#include "ActorDlg.h"
#include "TextInfoDlg.h"
#include "TagLinkDlg.h"
#include <cmath>
#include <thread>
#include "SettingsDlg.h"
#include "Version.h"
#include <dbt.h>
#include "ImageSearchDlg.h"
#include "NameListDlg.h"
#include "SeriesDlg.h"
#include "FileManageDlg.h"
#include "VideoCheckDlg.h"
#include "DupCheckDlg.h"
#include "StorageDlg.h"
#include "PluginRunDlg.h"
#include "PluginPickDlg.h"
#include "CoverPickDlg.h"
#include "WebHelper.h"
#include "DarkTheme.h"
#include "CountryCombo.h"
#include "VectorIcons.h"
#include "TextDraw.h"

#include <uxtheme.h>
#include <shlwapi.h>
#include <random>   // 홈 [랜덤 추천]
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "shlwapi.lib")   // AssocQueryString (F1 설명서를 기본 브라우저로)
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "msimg32.lib")   // AlphaBlend (영상 카드 덧그림 페이드)

// 홈 탭 도우미
namespace
{
	CString HomeBytesText(ULONGLONG b)
	{
		const wchar_t* units[] = { L"B", L"KB", L"MB", L"GB", L"TB" };
		double v = static_cast<double>(b);
		int u = 0;
		while (v >= 1024.0 && u < 4)
		{
			v /= 1024.0;
			++u;
		}
		CString s;
		if (u == 0)
			s.Format(L"%llu B", b);
		else
			s.Format(L"%.1f %s", v, units[u]);
		return s;
	}

	std::vector<CString> HomeSplitNames(const CString& s)
	{
		std::vector<CString> out;
		int pos = 0;
		for (;;)
		{
			CString t = s.Tokenize(L",", pos);
			if (pos < 0)
				break;
			t.Trim();
			if (!t.IsEmpty())
				out.push_back(t);
		}
		return out;
	}

	void HomeSelectInExplorer(HWND owner, const CString& path)
	{
		CString arg;
		arg.Format(L"/select,\"%s\"", static_cast<LPCWSTR>(path));
		::ShellExecuteW(owner, L"open", L"explorer.exe", arg, nullptr, SW_SHOWNORMAL);
	}
}

namespace
{
	void EnsureGdiPlus();   // GDI+ 시작 (아래 정의 - 앞쪽 코드에서도 쓰기 위해 미리 선언)
}

namespace
{
	const UINT WM_APP_REBUILD_CATS = WM_APP + 1;
	const UINT WM_APP_CARD_MEDIA = WM_APP + 2;   // 백그라운드에서 영상 해상도 · 재생 시간을 읽음 (lParam = CardMediaResult*)
	struct CardMediaResult
	{
		CString key;
		CMediaInfoLabel::Info info;
	};
	void DrawDefaultActorImage(CDC* dc, const CRect& img, const ActorInfo& a);   // 아래에서 정의 (사진 없는 배우 카드의 기본 이미지)
	const UINT WM_APP_SHOT_PROGRESS = WM_APP + 4;   // 스크린샷 추출 진행 (wParam = 끝난 장수, lParam = 전체)
	const UINT WM_APP_SHOT_DONE = WM_APP + 5;       // 스크린샷 추출 끝 (lParam = ShotResult*)

	const UINT WM_APP_PREVIEW_DONE = WM_APP + 6;    // 미리보기 영상 만들기 끝 (lParam = PreviewVideo::Result*)
	const UINT WM_APP_COVER_READY = WM_APP + 3;  // 백그라운드에서 영상 카드 이미지를 읽음 (lParam = CoverResult*)
	struct CoverResult
	{
		CString key;
		HBITMAP bmp = nullptr;   // 이미지가 없거나 못 읽으면 nullptr
		UINT gen = 0;
		int item = -1;           // 영상 항목 (그 카드만 다시 그리기)
	};

	enum Column { COL_NAME = 0, COL_TITLE, COL_SIZE, COL_DATE, COL_RATING, COL_RELEASE, COL_ACTORS, COL_STUDIO, COL_TAGS, COL_PATH, COL_COUNT };
	const int SORT_ACTORCOUNT = COL_COUNT;   // 정렬 콤보 전용 (목록 열 없음): 참여 배우 수
	// 정렬 콤보 · [리스트] 열 정렬 전용 (예전 목록 열에 없던 기준)
	const int SORT_CODE = COL_COUNT + 1;       // 품번
	const int SORT_LABEL = COL_COUNT + 2;      // 레이블
	const int SORT_DURATION = COL_COUNT + 3;   // 재생 시간 (읽어 둔 것만, 모르면 0)
	const int SORT_RES = COL_COUNT + 4;        // 해상도 (가로 × 세로)
	const int SORT_PLAYCOUNT = COL_COUNT + 5;  // 재생 횟수
	const int SORT_LASTPLAYED = COL_COUNT + 6; // 마지막 재생 (최근 본 순)
	const int SORT_LAST = SORT_LASTPLAYED;
	// 영상 탭 [리스트] 보기 열 (스프레드시트) → 정렬 기준
	//  체크 칸 + 커버 · 품번 · 날짜(발매일) · 별점 · 길이(재생 시간) · 제작사 / 레이블 · 배우 · 태그
	enum ListCol { LC_COVER = 0, LC_CODE, LC_RELEASE, LC_RATING, LC_DURATION, LC_PLAY, LC_STUDIO, LC_ACTORS, LC_TAGS, LC_COUNT };   // LC_PLAY = 재생 횟수
	const int kListSort[LC_COUNT] = { -1, SORT_CODE, COL_RELEASE, COL_RATING, SORT_DURATION, SORT_PLAYCOUNT, COL_STUDIO, COL_ACTORS, COL_TAGS };   // -1 = 커버 (정렬 없음), 제작사 / 레이블 = 제작사 기준
	bool SortDescFirst(int col)   // 처음 고르면 큰 값부터 (날짜 · 크기 · 별점 · 배우수 · 재생 시간 · 해상도)
	{
		return col == COL_DATE || col == COL_RATING || col == COL_SIZE || col == COL_RELEASE || col == SORT_ACTORCOUNT || col == SORT_DURATION || col == SORT_RES
			|| col == SORT_PLAYCOUNT || col == SORT_LASTPLAYED;
	}

	CString FormatSize(ULONGLONG b)
	{
		CString s;
		if (b < 1024ULL)                       s.Format(L"%llu B", b);
		else if (b < 1024ULL * 1024)           s.Format(L"%.1f KB", b / 1024.0);
		else if (b < 1024ULL * 1024 * 1024)    s.Format(L"%.1f MB", b / (1024.0 * 1024));
		else if (b < 1024ULL * 1024 * 1024 * 1024) s.Format(L"%.2f GB", b / (1024.0 * 1024 * 1024));
		else                                   s.Format(L"%.2f TB", b / (1024.0 * 1024 * 1024 * 1024));   // 테라 단위 (필터 용량 합계 등)
		return s;
	}

	CString FormatTime(ULONGLONG t)
	{
		if (t == 0) return CString();
		FILETIME ft = { static_cast<DWORD>(t & 0xFFFFFFFF), static_cast<DWORD>(t >> 32) };
		FILETIME local = {};
		SYSTEMTIME st = {};
		if (!::FileTimeToLocalFileTime(&ft, &local) || !::FileTimeToSystemTime(&local, &st))
			return CString();
		CString s;
		s.Format(L"%04d-%02d-%02d %02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
		return s;
	}

	// 검열 정보 색 (영상 카드 사각형 · 영상 상세 콤보 글자): 검열됨 회색 / 모자이크파괴 주황 / LTX 노랑 / 무수정 초록 / 유출 빨강, 해당없음 = CLR_DEFAULT
	COLORREF CensorColor(int censor)
	{
		static const COLORREF k[CVideoLibrary::kCensorCount] = {   // 저장 값 순서
			CLR_DEFAULT, RGB(0xA7, 0xB6, 0xC2), RGB(0xFF, 0xB0, 0x4C), RGB(0x5C, 0xD6, 0x8A), RGB(0xFF, 0x6B, 0x6B), RGB(0xE8, 0xD4, 0x4D)
		};
		return (censor >= 0 && censor < CVideoLibrary::kCensorCount) ? k[censor] : CLR_DEFAULT;
	}

	// 별점 글자 (반 별 단위): ★★★½☆
	CString RatingText(int r)
	{
		if (r <= 0) return CString();
		CString s;
		for (int i = 0; i < 5; ++i)
			s += (r >= i * 2 + 2) ? L'★' : (r == i * 2 + 1 ? L'½' : L'☆');
		return s;
	}

	// "YYYY-MM-DD" → SYSTEMTIME
	bool ParseDate(const CString& text, SYSTEMTIME& st)
	{
		int y = 0, m = 0, d = 0;
		if (text.IsEmpty() || swscanf_s(text, L"%d-%d-%d", &y, &m, &d) != 3)
			return false;
		if (y < 1601 || y > 9999 || m < 1 || m > 12 || d < 1 || d > 31)
			return false;
		st = {};
		st.wYear = static_cast<WORD>(y);
		st.wMonth = static_cast<WORD>(m);
		st.wDay = static_cast<WORD>(d);
		return true;
	}

	CString NormalizeTags(const CString& in)
	{
		CString out;
		int pos = 0;
		CString work = in;
		work.Replace(L';', L',');
		for (;;)
		{
			const int p = CVideoLibrary::FindListComma(work, pos);
			CString t = (p < 0) ? work.Mid(pos) : work.Mid(pos, p - pos);
			t.Trim();
			if (!t.IsEmpty())
			{
				if (!out.IsEmpty()) out += L", ";
				out += t;
			}
			if (p < 0) break;
			pos = p + 1;
		}
		return out;
	}

	CString LastErrorText(DWORD err)
	{
		LPWSTR buf = nullptr;
		::FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
			nullptr, err, 0, reinterpret_cast<LPWSTR>(&buf), 0, nullptr);
		CString s = buf ? buf : L"";
		if (buf) ::LocalFree(buf);
		s.Trim();
		CString r;
		r.Format(L"%s (코드 %lu)", static_cast<LPCWSTR>(s), err);
		return r;
	}

	// Ctrl 을 누르고 있음 (Ctrl + 클릭 = 카드 어디를 눌러도 체크)
	bool CheckKeyDown() { return (::GetKeyState(VK_CONTROL) & 0x8000) != 0; }

	bool MoveFileWithRetry(const CString& from, const CString& to)
	{
		// 플레이어가 파일 핸들을 늦게 놓는 경우를 대비해 몇 번 재시도
		for (int i = 0; i < 6; ++i)
		{
			if (::MoveFileExW(from, to, 0))
				return true;
			const DWORD e = ::GetLastError();
			if (e != ERROR_SHARING_VIOLATION && e != ERROR_ACCESS_DENIED)
				return false;
			::Sleep(150);
		}
		return false;
	}
}

namespace
{
	const COLORREF& kCardBack  = TCOL(TC_CARD);   // 카드 배경
	const COLORREF& kCardImage = TCOL(TC_THUMB);   // 사진 없을 때
	const COLORREF& kCardLine  = TCOL(TC_COMBO);   // 구분선
	const COLORREF& kCardSub   = TCOL(TC_SUB);   // 나이 / 별칭
	const COLORREF& kCardIcon  = TCOL(TC_LIGHT);   // ▶ / 필름 아이콘
	const COLORREF kFemale     = RGB(0xF5, 0x49, 0x8B);   // ♀
	const COLORREF kMale       = RGB(0x48, 0xAF, 0xF0);   // ♂
	const COLORREF kTransF     = RGB(0xF5, 0xA9, 0xB8);   // ⚧ 트랜스젠더 여성 (트랜스 깃발 분홍)
	const COLORREF kTransM     = RGB(0x5B, 0xCE, 0xFA);   // ⚧ 트랜스젠더 남성 (트랜스 깃발 하늘색)
	const COLORREF kIntersex   = RGB(0xFF, 0xD8, 0x00);   // ⚥ 인터섹스 (인터섹스 깃발 노랑)
	const COLORREF kNonBinary  = RGB(0xB5, 0x7E, 0xDC);   // ⚲ 논바이너리 (논바이너리 깃발 보라)

	// 성별 기호 + 색 (미지정이면 false). 기호는 TextFB 로 그려서 글꼴에 없으면 Segoe UI Symbol 등으로 대체
	bool GenderSymbol(const CString& g, CString& sym, COLORREF& col)
	{
		if (g == L"여성")                { sym = L"\x2640"; col = kFemale;    return true; }   // ♀
		if (g == L"남성")                { sym = L"\x2642"; col = kMale;      return true; }   // ♂
		if (g == L"트랜스젠더 여성")     { sym = L"\x26A7"; col = kTransF;    return true; }   // ⚧
		if (g == L"트랜스젠더 남성")     { sym = L"\x26A7"; col = kTransM;    return true; }   // ⚧
		if (g == L"인터섹스")            { sym = L"\x26A5"; col = kIntersex;  return true; }   // ⚥
		if (g == L"논바이너리")          { sym = L"\x26B2"; col = kNonBinary; return true; }   // ⚲
		return false;
	}
}

namespace
{

	// 폭 안에 들어가는 만큼 자르기 (공백이 있으면 공백에서 줄바꿈)
	int FitChars(CDC* dc, const CString& s, int start, int width, bool preferSpace)
	{
		int end = start;
		int lastSpace = -1;
		while (end < s.GetLength())
		{
			if (TextFB::Width(dc, s.Mid(start, end - start + 1)) > width)
				break;
			if (s[end] == L' ')
				lastSpace = end;
			++end;
		}
		if (end < s.GetLength() && preferSpace && lastSpace > start)
			end = lastSpace + 1;
		return (std::max)(end, start + 1);
	}

	void DrawPlayIcon(CDC* dc, int cx, int cy, int r, COLORREF col, COLORREF back)
	{
		(void)back;   // 벡터 아이콘: 재생 삼각형은 뚫려 있음
		VectorIcon::PlayCircle(dc, CRect(cx - r, cy - r, cx + r + 1, cy + r + 1), col);
	}

	// 사진 왼쪽 위 모서리에 대각선 리본 "별점: N" (빨간 띠, 흰 굵은 글씨)
	//  card: 카드 전체 (둥근 모서리 잘라내기용), img: 사진 영역
	void DrawRatingRibbon(CDC* dc, const CRect& card, const CRect& img, int radius, int rating, CFont* font)
	{
		if (rating <= 0 || !font)
			return;
		CString text;
		text = L"별점: " + CStarRatingCtrl::ScoreLabel(rating);   // 반 별 단위 → "3.5" (5점 만점) / "7/10" (10점 만점)

		LOGFONTW lf = {};
		font->GetLogFont(&lf);
		lf.lfWeight = FW_BOLD;
		lf.lfQuality = CLEARTYPE_QUALITY;

		CRgn clip;
		clip.CreateRoundRectRgn(card.left, card.top, card.right + 1, card.bottom + 1, radius, radius);
		dc->SelectClipRgn(&clip);
		dc->IntersectClipRect(img);
		{
			Gdiplus::Graphics g(dc->GetSafeHdc());
			g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
			g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
			Gdiplus::Font gf(dc->GetSafeHdc(), &lf);
			Gdiplus::StringFormat fmt;
			fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
			fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
			fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
			Gdiplus::RectF bound;
			g.MeasureString(text, -1, &gf, Gdiplus::PointF(0, 0), &fmt, &bound);
			const float bandH = bound.Height + 2.0f;          // 띠 두께
			// 글자가 모서리 삼각형 안에 들어가도록 띠 중심을 모서리에서 떨어뜨림
			const float c = (std::max)(bound.Width / 2.6f + bandH / 2.0f, bandH * 1.2f);
			g.TranslateTransform(img.left + c, img.top + c);
			g.RotateTransform(-45.0f);
			const float len = c * 4.0f + bound.Width;        // 넉넉히 (사진 밖은 잘림)
			// 별점별 띠 색: 1 #394B59 / 2 #63411E / 3 #A66321 / 4 #A82A2A / 5 #FF2F39
			static const COLORREF kRibbon[5] = {
				TCOL(TC_COMBO), RGB(0x63, 0x41, 0x1E), RGB(0xA6, 0x63, 0x21), RGB(0xA8, 0x2A, 0x2A), RGB(0xFF, 0x2F, 0x39)
			};
			const COLORREF rc = kRibbon[(std::min)((rating + 1) / 2, 5) - 1];   // 반 별은 올림한 별 수의 색
			Gdiplus::SolidBrush band(Gdiplus::Color(235, GetRValue(rc), GetGValue(rc), GetBValue(rc)));
			g.FillRectangle(&band, -len / 2, -bandH / 2, len, bandH);
			Gdiplus::SolidBrush white(Gdiplus::Color(255, 255, 255, 255));
			g.DrawString(text, -1, &gf, Gdiplus::RectF(-len / 2, -bandH / 2, len, bandH), &fmt, &white);
		}
		dc->SelectClipRgn(nullptr);
	}

	// 카드 체크 칸 (윈도우 11 모양): 체크 = 강조색 바탕 + 어두운 체크 표시, 빈 칸 = 반투명 어두운 바탕 + 흰 테두리
	//  antialias = false: 색 키 투명 창(미리보기 위 글자 창) 용 - 부드러운 가장자리가 투명 색(거의 검정)과 섞여 모서리가 검게 보이지 않도록
	void DrawCardCheck(CDC* dc, const CRect& area, bool checked, bool antialias = true)
	{
		if (!antialias && !checked)
		{
			// 색 키 창의 빈 칸: 반투명 바탕은 투명 색과 섞여 칙칙해지고, 부드럽게 하지 않은 얇은 GDI+ 테두리는 계단이 고르지 않아
			//  찌그러진 사각형처럼 보임 → GDI RoundRect 로 불투명하게 (위아래 · 좌우 대칭으로 깔끔한 모양)
			const int rr = (std::max)(4, area.Width() * 44 / 100);   // 모서리 지름 (아래 r * 2 와 같은 비율)
			CPen pen(PS_SOLID, (std::max)(1, (area.Width() * 7 + 50) / 100), RGB(255, 255, 255));
			CBrush brush(RGB(0x2A, 0x2A, 0x2A));
			CPen* oldPen = dc->SelectObject(&pen);
			CBrush* oldBrush = dc->SelectObject(&brush);
			dc->RoundRect(area, CPoint(rr, rr));
			dc->SelectObject(oldBrush);
			dc->SelectObject(oldPen);
			return;
		}
		Gdiplus::Graphics g(dc->GetSafeHdc());
		g.SetSmoothingMode(antialias ? Gdiplus::SmoothingModeAntiAlias : Gdiplus::SmoothingModeNone);
		const float x = static_cast<float>(area.left) + 0.5f, y = static_cast<float>(area.top) + 0.5f;
		const float w = static_cast<float>(area.Width()) - 1.0f, h = static_cast<float>(area.Height()) - 1.0f;
		const float r = (std::max)(2.0f, w * 0.22f);
		Gdiplus::GraphicsPath box;
		box.AddArc(x, y, r * 2, r * 2, 180, 90);
		box.AddArc(x + w - r * 2, y, r * 2, r * 2, 270, 90);
		box.AddArc(x + w - r * 2, y + h - r * 2, r * 2, r * 2, 0, 90);
		box.AddArc(x, y + h - r * 2, r * 2, r * 2, 90, 90);
		box.CloseFigure();
		if (checked)
		{
			Gdiplus::SolidBrush fill(Gdiplus::Color(255, 0x4C, 0xC2, 0xFF));
			g.FillPath(&fill, &box);
			Gdiplus::Pen mark(Gdiplus::Color(255, 0x10, 0x10, 0x10), (std::max)(1.6f, w * 0.12f));
			mark.SetStartCap(Gdiplus::LineCapRound);
			mark.SetEndCap(Gdiplus::LineCapRound);
			mark.SetLineJoin(Gdiplus::LineJoinRound);
			const Gdiplus::PointF pts[3] = {
				Gdiplus::PointF(x + w * 0.24f, y + h * 0.52f),
				Gdiplus::PointF(x + w * 0.42f, y + h * 0.70f),
				Gdiplus::PointF(x + w * 0.76f, y + h * 0.32f) };
			g.DrawLines(&mark, pts, 3);
		}
		else
		{
			Gdiplus::SolidBrush fill(Gdiplus::Color(140, 0x20, 0x20, 0x20));
			g.FillPath(&fill, &box);
			Gdiplus::Pen border(Gdiplus::Color(230, 0xFF, 0xFF, 0xFF), (std::max)(1.2f, w * 0.07f));
			g.DrawPath(&border, &box);
		}
	}

	// 하트 (24x24 설계 좌표를 area 에 맞춤), alpha 로 반투명
	void DrawHeart(CDC* dc, const CRect& area, COLORREF col, BYTE alpha, bool shadow)
	{
		Gdiplus::Graphics g(dc->GetSafeHdc());
		g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		const float scale = (std::min)(area.Width(), area.Height()) / 24.0f;
		auto build = [](Gdiplus::GraphicsPath& p)
		{
			p.StartFigure();
			p.AddLine(12.0f, 21.35f, 10.55f, 20.03f);
			p.AddBezier(10.55f, 20.03f, 5.4f, 15.36f, 2.0f, 12.28f, 2.0f, 8.5f);
			p.AddBezier(2.0f, 8.5f, 2.0f, 5.42f, 4.42f, 3.0f, 7.5f, 3.0f);
			p.AddBezier(7.5f, 3.0f, 9.24f, 3.0f, 10.91f, 3.81f, 12.0f, 5.09f);
			p.AddBezier(12.0f, 5.09f, 13.09f, 3.81f, 14.76f, 3.0f, 16.5f, 3.0f);
			p.AddBezier(16.5f, 3.0f, 19.58f, 3.0f, 22.0f, 5.42f, 22.0f, 8.5f);
			p.AddBezier(22.0f, 8.5f, 22.0f, 12.28f, 18.6f, 15.36f, 13.45f, 20.04f);
			p.CloseFigure();
		};
		if (shadow)
		{
			// 밝은 사진 위에서도 보이도록 살짝 그림자
			Gdiplus::GraphicsPath sp;
			build(sp);
			Gdiplus::Matrix m;
			m.Translate(area.left + 1.0f, area.top + 1.5f);
			m.Scale(scale, scale);
			sp.Transform(&m);
			Gdiplus::SolidBrush sb(Gdiplus::Color(70, 0, 0, 0));
			g.FillPath(&sb, &sp);
		}
		Gdiplus::GraphicsPath path;
		build(path);
		Gdiplus::Matrix m;
		m.Translate(static_cast<Gdiplus::REAL>(area.left), static_cast<Gdiplus::REAL>(area.top));
		m.Scale(scale, scale);
		path.Transform(&m);
		Gdiplus::SolidBrush br(Gdiplus::Color(alpha, GetRValue(col), GetGValue(col), GetBValue(col)));
		g.FillPath(&br, &path);
	}

}

namespace
{
	// 꼬리표 아이콘 (왼쪽이 뾰족, 구멍 하나)
	void DrawTagIcon(CDC* dc, int cx, int cy, int r, COLORREF col, COLORREF back)
	{
		(void)back;
		VectorIcon::Tag(dc, CRect(cx - r - 1, cy - r - 1, cx + r + 2, cy + r + 2), col);
	}

	// 사람 아이콘 (머리 + 어깨)
	void DrawPersonIcon(CDC* dc, int cx, int cy, int r, COLORREF col)
	{
		VectorIcon::Person(dc, CRect(cx - r - 1, cy - r - 1, cx + r + 2, cy + r + 2), col);
	}

	// 사진이 없는 배우 카드의 기본 이미지
	//  - 성별 미지정: 흰 사람 (Font Awesome user) — 원본 SVG 처럼 사진 높이의 약 47%, 가운데
	//  - 여성 / 남성: 흰 실루엣 중 하나를 배우 이름으로 골라 표시 (배우마다 다르지만 늘 같은 이미지)
	void DrawDefaultActorImage(CDC* dc, const CRect& img, const ActorInfo& a)
	{
		const CString& gender = a.gender;
		const bool female = CVideoLibrary::IsFemaleLike(gender), male = CVideoLibrary::IsMaleLike(gender);   // 트랜스젠더 여성 / 남성도 같은 실루엣
		const int count = female ? VectorIcon::FemaleCount() : (male ? VectorIcon::MaleCount() : 0);
		if (count > 0)
		{
			// 이름 해시(FNV-1a)로 고름 → 무작위처럼 섞이지만 다시 그려도 바뀌지 않음
			UINT h = 2166136261u;
			for (int i = 0; i < a.name.GetLength(); ++i)
				h = (h ^ static_cast<UINT>(a.name[i])) * 16777619u;
			const int index = static_cast<int>(h % static_cast<UINT>(count));
			if (female)
				VectorIcon::Female(dc, img, RGB(255, 255, 255), index, 0.94);
			else
				VectorIcon::Male(dc, img, RGB(255, 255, 255), index, 0.94);
			return;
		}
		if (!female && !male)   // 미지정 · 인터섹스 · 논바이너리: 흰 사람
		{
			const int side = (std::max)(1, (std::min)(img.Width(), img.Height()));
			const double fill = (std::min)(1.0, img.Height() * (512.0 / 1080.0) / (side * 22.0 / 24.0));
			VectorIcon::User(dc, img, RGB(255, 255, 255), fill);
			return;
		}
		CRect pr = img;
		pr.top += img.Height() / 6;   // 사람 모양이 아래쪽까지 차도록
		VectorIcon::Person(dc, pr, TCOL(TC_BORDER), 0.8);
	}
}

namespace
{
	// 큰 꼬리표 아이콘 (왼쪽이 뾰족, 둥근 모서리, 구멍 하나) - 태그 카드
	void DrawBigTagIcon(CDC* dc, const CRect& area, COLORREF col, COLORREF hole)
	{
		(void)hole;
		VectorIcon::Tag(dc, area, col, 0.85);   // 태그 카드 기본 이미지
	}

	// 비디오 카메라 아이콘 (둥근 몸체 + 오른쪽 렌즈)
	void DrawCameraIcon(CDC* dc, const CRect& area, COLORREF col)
	{
		VectorIcon::Camera(dc, area, col, 0.87);   // 스튜디오 카드 기본 이미지 (원본 SVG 처럼 폭 = 높이의 약 80%)
	}
}

namespace
{
	// 이미지 파일 → w×h 32비트 DIB (비율 유지 · 가운데 · 남는 곳은 배경색) - 백그라운드 스레드용 (화면 DC 를 쓰지 않음)
	//  portrait: 세로 카드용 - 가로가 더 긴 이미지는 오른쪽 절반, 세로가 더 긴 이미지는 전체를 폭에 맞춤 (넘치는 위아래는 가운데 기준으로 잘라냄)
	//  whole: 세로 커버 파일(_V) - 가로가 더 길어도 반으로 자르지 않고 전체를 폭에 맞춤
	HBITMAP MakeCoverBitmap(const CString& file, int w, int h, COLORREF back, bool portrait = false, bool whole = false, bool fill = false)
	{
		CImage img;
		if (file.IsEmpty() || !LoadImageFileSfw(img, file) || img.IsNull())   // SFW: 모자이크 (백그라운드 스레드)
			return nullptr;
		BITMAPINFO bi = {};
		bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
		bi.bmiHeader.biWidth = w;
		bi.bmiHeader.biHeight = -h;
		bi.bmiHeader.biPlanes = 1;
		bi.bmiHeader.biBitCount = 32;
		bi.bmiHeader.biCompression = BI_RGB;
		void* bits = nullptr;
		HBITMAP bmp = ::CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
		if (!bmp)
			return nullptr;
		HDC mem = ::CreateCompatibleDC(nullptr);
		HGDIOBJ old = ::SelectObject(mem, bmp);
		HBRUSH br = ::CreateSolidBrush(back);
		RECT all = { 0, 0, w, h };
		::FillRect(mem, &all, br);
		::DeleteObject(br);
		if (portrait)
		{
			const int iw0 = img.GetWidth(), ih0 = img.GetHeight();
			int sx = 0, sw = iw0;
			if (iw0 > ih0 && !whole)
			{
				sx = iw0 / 2;            // 가로가 더 긴 이미지: 오른쪽 절반 (앞표지)
				sw = iw0 - sx;
			}
			int sy = 0, sh = ih0;
			const double scale = static_cast<double>(w) / (std::max)(1, sw);   // 폭에 맞춤
			int dh = static_cast<int>(sh * scale + 0.5);
			int dy = 0;
			if (dh > h)
			{
				sh = (std::max)(1, static_cast<int>(h / scale + 0.5));   // 넘치는 위아래는 잘라냄 (가운데)
				sy = (ih0 - sh) / 2;
				dh = h;
			}
			else
				dy = (h - dh) / 2;       // 모자라면 위아래 여백 (배경색)
			::SetStretchBltMode(mem, HALFTONE);
			::SetBrushOrgEx(mem, 0, 0, nullptr);
			img.StretchBlt(mem, 0, dy, w, (std::max)(1, dh), sx, sy, sw, sh, SRCCOPY);
			::SelectObject(mem, old);
			::DeleteDC(mem);
			return bmp;
		}
		const double iw = img.GetWidth(), ih = img.GetHeight();
		if (fill)
		{
			// 비율을 유지한 채 칸을 가득 채움 (넘치는 쪽은 가운데 기준으로 잘라냄 - 홈 큰 이미지 배너)
			const double s = (std::max)(w / iw, h / ih);
			const int sw = (std::max)(1, (std::min)(static_cast<int>(iw), static_cast<int>(w / s + 0.5)));
			const int sh = (std::max)(1, (std::min)(static_cast<int>(ih), static_cast<int>(h / s + 0.5)));
			::SetStretchBltMode(mem, HALFTONE);
			::SetBrushOrgEx(mem, 0, 0, nullptr);
			img.StretchBlt(mem, 0, 0, w, h, (static_cast<int>(iw) - sw) / 2, (static_cast<int>(ih) - sh) / 2, sw, sh, SRCCOPY);
			::SelectObject(mem, old);
			::DeleteDC(mem);
			return bmp;
		}
		// 비율을 유지한 채 이미지 전체가 카드 이미지 칸에 들어가도록 맞춤 (자르지 않음, 가운데 정렬)
		const double scale = (std::min)(w / iw, h / ih);
		const int dw = (std::max)(1, (std::min)(w, static_cast<int>(iw * scale + 0.5)));
		const int dh = (std::max)(1, (std::min)(h, static_cast<int>(ih * scale + 0.5)));
		::SetStretchBltMode(mem, HALFTONE);
		::SetBrushOrgEx(mem, 0, 0, nullptr);
		img.StretchBlt(mem, (w - dw) / 2, (h - dh) / 2, dw, dh, 0, 0, static_cast<int>(iw), static_cast<int>(ih), SRCCOPY);
		::SelectObject(mem, old);
		::DeleteDC(mem);
		return bmp;
	}

	// MakeCoverBitmap 으로 만든 커버에서 실제 이미지 영역 (가장자리의 배경색(back)만 있는 줄 · 칸을 뺀 나머지, 비트맵 좌표)
	//  - 32비트 DIB 가 아니면 비트맵 전체
	CRect CoverContentRect(HBITMAP bmp, COLORREF back)
	{
		DIBSECTION ds = {};
		if (!bmp || ::GetObject(bmp, sizeof(ds), &ds) != sizeof(ds) || !ds.dsBm.bmBits || ds.dsBm.bmBitsPixel != 32)
		{
			BITMAP bm = {};
			if (bmp)
				::GetObject(bmp, sizeof(bm), &bm);
			return CRect(0, 0, bm.bmWidth, bm.bmHeight);
		}
		const int w = ds.dsBm.bmWidth, h = ds.dsBm.bmHeight;
		const bool topDown = ds.dsBmih.biHeight < 0;
		const BYTE* base = static_cast<const BYTE*>(ds.dsBm.bmBits);
		const DWORD key = (static_cast<DWORD>(GetRValue(back)) << 16) | (static_cast<DWORD>(GetGValue(back)) << 8) | GetBValue(back);
		auto px = [&](int x, int y) -> DWORD
		{
			const int row = topDown ? y : (h - 1 - y);
			return reinterpret_cast<const DWORD*>(base + static_cast<size_t>(row) * ds.dsBm.bmWidthBytes)[x] & 0x00FFFFFF;
		};
		auto rowEmpty = [&](int y) { for (int x = 0; x < w; ++x) if (px(x, y) != key) return false; return true; };
		auto colEmpty = [&](int x, int y0, int y1) { for (int y = y0; y < y1; ++y) if (px(x, y) != key) return false; return true; };
		int top = 0, bottom = h;
		while (top < bottom && rowEmpty(top)) ++top;
		while (bottom > top && rowEmpty(bottom - 1)) --bottom;
		if (top >= bottom)
			return CRect(0, 0, 0, 0);   // 전부 배경색
		int left = 0, right = w;
		while (left < right && colEmpty(left, top, bottom)) ++left;
		while (right > left && colEmpty(right - 1, top, bottom)) --right;
		return CRect(left, top, right, bottom);
	}
}

namespace
{
	// GDI+ 는 처음 쓸 때 한 번 시작 (프로그램이 끝날 때까지 유지)
	void EnsureGdiPlus()
	{
		static ULONG_PTR token = 0;
		if (!token)
		{
			Gdiplus::GdiplusStartupInput input;
			Gdiplus::GdiplusStartup(&token, &input, nullptr);
		}
	}
}

// 메인 창에서만 쓰는 작은 창들 (예전에는 RuliTissueDlg.cpp 안에 있었음 - 위 도우미를 씀)
#include "InputDlg.h"
#include "CollectionEditDlg.h"
#include "FolderManageDlg.h"
#include "ScanProgressDlg.h"   // 시작 때 파일 확인 · [새로고침] 진행 창
