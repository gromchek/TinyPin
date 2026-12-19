#include <windows.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <vector>
#include "config.h"

#ifndef DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
#define DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 ( ( HANDLE ) - 4 )
#endif

const int HOTKEY_ID = 1;
const int TIMER_ID = 1;
const int WM_TRAYICON = WM_APP + 1;

const UINT MENU_UNPIN_ALL = 1;
const UINT MENU_OPEN_CONFIG = 2;
const UINT MENU_EXIT = 3;

const int BORDER_WIDTH = 4;
const COLORREF BORDER_COLOR = RGB( 0, 120, 215 );
const COLORREF COLOR_KEY = RGB( 255, 0, 255 );

struct PinnedWindow
{
	HWND target;
	HWND overlay;
	RECT lastRect;
};

HINSTANCE g_hInst = nullptr;
HWND g_hiddenWnd = nullptr;
NOTIFYICONDATA g_nid = {};
std::vector<PinnedWindow> g_pinned;

void EnablePerMonitorDpiAwareness();
void TogglePin();
void PinWindow( HWND target );
void UnpinAt( size_t idx );
void UnpinAll();
void UpdateOverlayPosition( PinnedWindow &pw );
void UpdateAllOverlays();
void UpdateTimer();
void CreateTrayIcon();
void RemoveTrayIcon();
void ShowContextMenu();
int FindPinned( HWND target );
HWND CreateOverlayWindow();

LRESULT CALLBACK HiddenWndProc( HWND, UINT, WPARAM, LPARAM );
LRESULT CALLBACK OverlayWndProc( HWND, UINT, WPARAM, LPARAM );

void EnablePerMonitorDpiAwareness()
{
	HMODULE user32 = GetModuleHandleW( L"user32.dll" );
	if( user32 )
	{
		using Fn = BOOL( WINAPI * )( HANDLE );
		auto fn = (Fn)GetProcAddress( user32, "SetProcessDpiAwarenessContext" );
		if( fn )
		{
			if( fn( DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 ) )
			{
				return;
			}
			if( GetLastError() == ERROR_ACCESS_DENIED )
			{
				return;
			}
		}
	}
	HMODULE shcore = LoadLibraryW( L"shcore.dll" );
	if( shcore )
	{
		using Fn = HRESULT( WINAPI * )( int );
		auto fn = (Fn)GetProcAddress( shcore, "SetProcessDpiAwareness" );
		if( fn && SUCCEEDED( fn( 2 ) ) )
		{
			return; // PROCESS_PER_MONITOR_DPI_AWARE
		}
	}
	SetProcessDPIAware();
}

int WINAPI wWinMain( HINSTANCE hInstance, HINSTANCE, PWSTR, int )
{
	g_hInst = hInstance;
	EnablePerMonitorDpiAwareness();

	WNDCLASS wc = {};
	wc.lpfnWndProc = HiddenWndProc;
	wc.hInstance = hInstance;
	wc.lpszClassName = L"TinyPinHidden";
	RegisterClass( &wc );

	WNDCLASS wcOverlay = {};
	wcOverlay.lpfnWndProc = OverlayWndProc;
	wcOverlay.hInstance = hInstance;
	wcOverlay.lpszClassName = L"TinyPinOverlay";
	wcOverlay.hCursor = LoadCursor( nullptr, IDC_ARROW );
	RegisterClass( &wcOverlay );

	g_hiddenWnd =
		CreateWindowEx( 0, L"TinyPinHidden", L"TinyPin", 0, 0, 0, 0, 0, nullptr, nullptr, hInstance, nullptr );

	// Load config and register the hotkey from it.
	Config cfg = LoadConfig( GetConfigPath() );
	if( !RegisterHotKey( g_hiddenWnd, HOTKEY_ID, cfg.modifiers | MOD_NOREPEAT, cfg.vk ) )
	{
		std::wstring msg = L"Failed to register hotkey: " + FormatModifiers( cfg.modifiers ) + L"+" +
						   FormatKey( cfg.vk ) + L"\n\nConfig file: " + GetConfigPath() +
						   L"\n\nEdit the config and restart TinyPin.";
		MessageBoxW( nullptr, msg.c_str(), L"TinyPin", MB_ICONWARNING | MB_OK );
		// Continue anyway - tray menu still available.
	}

	CreateTrayIcon();

	MSG msg;
	while( GetMessage( &msg, nullptr, 0, 0 ) )
	{
		TranslateMessage( &msg );
		DispatchMessage( &msg );
	}

	RemoveTrayIcon();
	UnregisterHotKey( g_hiddenWnd, HOTKEY_ID );
	return 0;
}

LRESULT CALLBACK HiddenWndProc( HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam )
{
	switch( msg )
	{
	case WM_HOTKEY:
		if( wParam == HOTKEY_ID )
		{
			TogglePin();
		}
		return 0;
	case WM_TIMER:
		if( wParam == TIMER_ID )
		{
			UpdateAllOverlays();
		}
		return 0;
	case WM_TRAYICON:
		if( lParam == WM_RBUTTONUP )
		{
			ShowContextMenu();
		}
		return 0;
	case WM_COMMAND:
	{
		UINT id = LOWORD( wParam );
		if( id == MENU_EXIT )
		{
			PostQuitMessage( 0 );
		}
		else if( id == MENU_UNPIN_ALL )
		{
			UnpinAll();
		}
		else if( id == MENU_OPEN_CONFIG )
		{
			ShellExecuteW( nullptr, L"open", GetConfigPath().c_str(), nullptr, nullptr, SW_SHOWNORMAL );
		}
		return 0;
	}
	case WM_DESTROY:
		UnpinAll();
		RemoveTrayIcon();
		UnregisterHotKey( hwnd, HOTKEY_ID );
		PostQuitMessage( 0 );
		return 0;
	}
	return DefWindowProc( hwnd, msg, wParam, lParam );
}

LRESULT CALLBACK OverlayWndProc( HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam )
{
	switch( msg )
	{
	case WM_DPICHANGED:
		// We manage the overlay position/size ourselves, so ignore the
		// suggested rectangle that DefWindowProc would otherwise apply.
		return 0;
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint( hwnd, &ps );
		RECT rc;
		GetClientRect( hwnd, &rc );

		HBRUSH hKeyBrush = CreateSolidBrush( COLOR_KEY );
		FillRect( hdc, &rc, hKeyBrush );
		DeleteObject( hKeyBrush );

		HPEN hPen = CreatePen( PS_SOLID, BORDER_WIDTH, BORDER_COLOR );
		HGDIOBJ oldPen = SelectObject( hdc, hPen );
		HGDIOBJ oldBrush = SelectObject( hdc, GetStockObject( NULL_BRUSH ) );
		int offset = BORDER_WIDTH / 2;
		Rectangle( hdc, offset, offset, rc.right - offset, rc.bottom - offset );
		SelectObject( hdc, oldPen );
		SelectObject( hdc, oldBrush );
		DeleteObject( hPen );

		EndPaint( hwnd, &ps );
		return 0;
	}
	case WM_ERASEBKGND:
		return 1;
	}
	return DefWindowProc( hwnd, msg, wParam, lParam );
}

HWND CreateOverlayWindow()
{
	HWND h = CreateWindowEx( WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"TinyPinOverlay",
							 nullptr, WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, g_hInst, nullptr );
	if( h )
	{
		SetLayeredWindowAttributes( h, COLOR_KEY, 0, LWA_COLORKEY );
	}
	return h;
}

void UpdateTimer()
{
	if( g_pinned.empty() )
	{
		KillTimer( g_hiddenWnd, TIMER_ID );
	}
	else
	{
		SetTimer( g_hiddenWnd, TIMER_ID, 30, nullptr );
	}
}

int FindPinned( HWND target )
{
	for( size_t i = 0; i < g_pinned.size(); ++i )
	{
		if( g_pinned[i].target == target )
		{
			return (int)i;
		}
	}
	return -1;
}

void UnpinAt( size_t idx )
{
	if( idx >= g_pinned.size() )
	{
		return;
	}
	PinnedWindow pw = g_pinned[idx];
	if( pw.target && IsWindow( pw.target ) )
	{
		SetWindowPos( pw.target, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE );
	}
	if( pw.overlay )
	{
		DestroyWindow( pw.overlay );
	}
	g_pinned.erase( g_pinned.begin() + idx );
	UpdateTimer();
}

void UnpinAll()
{
	for( auto &pw : g_pinned )
	{
		if( pw.target && IsWindow( pw.target ) )
		{
			SetWindowPos( pw.target, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE );
		}
		if( pw.overlay )
		{
			DestroyWindow( pw.overlay );
		}
	}
	g_pinned.clear();
	UpdateTimer();
}

void UpdateOverlayPosition( PinnedWindow &pw )
{
	if( IsIconic( pw.target ) )
	{
		ShowWindow( pw.overlay, SW_HIDE );
		return;
	}
	ShowWindow( pw.overlay, SW_SHOWNOACTIVATE );

	RECT rect;
	if( FAILED( DwmGetWindowAttribute( pw.target, DWMWA_EXTENDED_FRAME_BOUNDS, &rect, sizeof( rect ) ) ) )
	{
		GetWindowRect( pw.target, &rect );
	}

	RECT newRect = { rect.left - BORDER_WIDTH, rect.top - BORDER_WIDTH, rect.right + BORDER_WIDTH,
					 rect.bottom + BORDER_WIDTH };
	if( EqualRect( &newRect, &pw.lastRect ) )
	{
		return;
	}
	pw.lastRect = newRect;

	SetWindowPos( pw.overlay, HWND_TOPMOST, newRect.left, newRect.top, newRect.right - newRect.left,
				  newRect.bottom - newRect.top, SWP_NOACTIVATE );
	InvalidateRect( pw.overlay, nullptr, FALSE );
}

void UpdateAllOverlays()
{
	for( size_t i = 0; i < g_pinned.size(); )
	{
		if( !g_pinned[i].target || !IsWindow( g_pinned[i].target ) )
		{
			UnpinAt( i );
			continue;
		}
		UpdateOverlayPosition( g_pinned[i] );
		++i;
	}
}

void PinWindow( HWND target )
{
	if( !IsWindow( target ) )
	{
		return;
	}
	if( FindPinned( target ) >= 0 )
	{
		return;
	}

	SetWindowPos( target, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE );

	HWND overlay = CreateOverlayWindow();
	if( !overlay )
	{
		return;
	}

	PinnedWindow pw{ target, overlay, {} };
	g_pinned.push_back( pw );

	ShowWindow( overlay, SW_SHOWNOACTIVATE );
	UpdateOverlayPosition( g_pinned.back() );
	UpdateTimer();
}

void TogglePin()
{
	HWND fg = GetForegroundWindow();
	if( !fg )
	{
		return;
	}
	int idx = FindPinned( fg );
	if( idx >= 0 )
	{
		UnpinAt( (size_t)idx );
	}
	else
	{
		PinWindow( fg );
	}
}

void CreateTrayIcon()
{
	ZeroMemory( &g_nid, sizeof( g_nid ) );
	g_nid.cbSize = sizeof( g_nid );
	g_nid.hWnd = g_hiddenWnd;
	g_nid.uID = 1;
	g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
	g_nid.uCallbackMessage = WM_TRAYICON;
	g_nid.hIcon = LoadIcon( nullptr, IDI_APPLICATION );
	lstrcpy( g_nid.szTip, L"TinyPin" );
	Shell_NotifyIcon( NIM_ADD, &g_nid );
}

void RemoveTrayIcon()
{
	Shell_NotifyIcon( NIM_DELETE, &g_nid );
}

void ShowContextMenu()
{
	HMENU hMenu = CreatePopupMenu();

	UINT flags = MF_STRING;
	if( g_pinned.empty() )
	{
		flags |= MF_GRAYED;
	}
	AppendMenu( hMenu, flags, MENU_UNPIN_ALL, L"Unpin all" );
	AppendMenu( hMenu, MF_SEPARATOR, 0, nullptr );
	AppendMenu( hMenu, MF_STRING, MENU_OPEN_CONFIG, L"Open config" );
	AppendMenu( hMenu, MF_STRING, MENU_EXIT, L"Exit" );

	SetForegroundWindow( g_hiddenWnd );
	POINT pt;
	GetCursorPos( &pt );
	TrackPopupMenu( hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, g_hiddenWnd, nullptr );
	DestroyMenu( hMenu );
}
