#include "config.h"
#include <cwctype>
#include <vector>

namespace
{

std::wstring ToLower( std::wstring s )
{
	for( auto &c : s )
	{
		c = (wchar_t)towlower( c );
	}
	return s;
}

std::wstring Trim( const std::wstring &s )
{
	size_t a = 0, b = s.size();
	while( a < b && iswspace( s[a] ) )
	{
		++a;
	}
	while( b > a && iswspace( s[b - 1] ) )
	{
		--b;
	}
	return s.substr( a, b - a );
}

// Parse "Ctrl+Alt+Shift+Win" -> combination of MOD_* flags.
// Unknown tokens are ignored. Empty string -> 0.
UINT ParseModifiers( const std::wstring &str )
{
	UINT mods = 0;
	std::wstring cur;
	auto flush = [&]() {
		if( cur.empty() )
		{
			return;
		}
		std::wstring l = ToLower( cur );
		if( l == L"ctrl" || l == L"control" )
		{
			mods |= MOD_CONTROL;
		}
		else if( l == L"alt" )
		{
			mods |= MOD_ALT;
		}
		else if( l == L"shift" )
		{
			mods |= MOD_SHIFT;
		}
		else if( l == L"win" || l == L"windows" )
		{
			mods |= MOD_WIN;
		}
		cur.clear();
	};
	for( wchar_t c : str )
	{
		if( c == L'+' )
		{
			flush();
		}
		else
		{
			cur += c;
		}
	}
	flush();
	return mods;
}

// Parse key name -> virtual-key code. Returns 0 if unknown.
UINT ParseKey( const std::wstring &str )
{
	std::wstring s = Trim( str );
	if( s.empty() )
	{
		return 0;
	}

	std::wstring l = ToLower( s );

	// F1 .. F24
	if( l.size() >= 2 && l[0] == L'f' )
	{
		int n = 0;
		bool ok = true;
		for( size_t i = 1; i < l.size(); ++i )
		{
			if( l[i] < L'0' || l[i] > L'9' )
			{
				ok = false;
				break;
			}
			n = n * 10 + ( l[i] - L'0' );
		}
		if( ok && n >= 1 && n <= 24 )
		{
			return (UINT)( VK_F1 + ( n - 1 ) );
		}
	}

	// Named keys
	if( l == L"space" )
	{
		return VK_SPACE;
	}
	if( l == L"tab" )
	{
		return VK_TAB;
	}
	if( l == L"enter" || l == L"return" )
	{
		return VK_RETURN;
	}
	if( l == L"esc" || l == L"escape" )
	{
		return VK_ESCAPE;
	}
	if( l == L"backspace" || l == L"back" )
	{
		return VK_BACK;
	}
	if( l == L"delete" || l == L"del" )
	{
		return VK_DELETE;
	}
	if( l == L"insert" || l == L"ins" )
	{
		return VK_INSERT;
	}
	if( l == L"home" )
	{
		return VK_HOME;
	}
	if( l == L"end" )
	{
		return VK_END;
	}
	if( l == L"pageup" || l == L"pgup" )
	{
		return VK_PRIOR;
	}
	if( l == L"pagedown" || l == L"pgdn" )
	{
		return VK_NEXT;
	}
	if( l == L"left" )
	{
		return VK_LEFT;
	}
	if( l == L"right" )
	{
		return VK_RIGHT;
	}
	if( l == L"up" )
	{
		return VK_UP;
	}
	if( l == L"down" )
	{
		return VK_DOWN;
	}
	if( l == L"pause" )
	{
		return VK_PAUSE;
	}
	if( l == L"printscreen" || l == L"prtsc" )
	{
		return VK_SNAPSHOT;
	}
	if( l == L"capslock" )
	{
		return VK_CAPITAL;
	}
	if( l == L"numlock" )
	{
		return VK_NUMLOCK;
	}
	if( l == L"scrolllock" )
	{
		return VK_SCROLL;
	}

	// Single character (letter / digit)
	if( s.size() == 1 )
	{
		wchar_t c = (wchar_t)towupper( s[0] );
		if( ( c >= L'A' && c <= L'Z' ) || ( c >= L'0' && c <= L'9' ) )
		{
			return (UINT)c;
		}
		SHORT vk = VkKeyScanW( s[0] );
		if( vk != -1 )
		{
			return (UINT)( vk & 0xFF );
		}
	}

	return 0;
}

std::wstring KeyName( UINT vk )
{
	if( vk >= VK_F1 && vk <= VK_F24 )
	{
		return L"F" + std::to_wstring( (int)( vk - VK_F1 + 1 ) );
	}
	switch( vk )
	{
	case VK_SPACE:
		return L"Space";
	case VK_TAB:
		return L"Tab";
	case VK_RETURN:
		return L"Enter";
	case VK_ESCAPE:
		return L"Esc";
	case VK_BACK:
		return L"Backspace";
	case VK_DELETE:
		return L"Delete";
	case VK_INSERT:
		return L"Insert";
	case VK_HOME:
		return L"Home";
	case VK_END:
		return L"End";
	case VK_PRIOR:
		return L"PageUp";
	case VK_NEXT:
		return L"PageDown";
	case VK_LEFT:
		return L"Left";
	case VK_RIGHT:
		return L"Right";
	case VK_UP:
		return L"Up";
	case VK_DOWN:
		return L"Down";
	case VK_PAUSE:
		return L"Pause";
	case VK_SNAPSHOT:
		return L"PrintScreen";
	case VK_CAPITAL:
		return L"CapsLock";
	case VK_NUMLOCK:
		return L"NumLock";
	case VK_SCROLL:
		return L"ScrollLock";
	}
	if( ( vk >= 'A' && vk <= 'Z' ) || ( vk >= '0' && vk <= '9' ) )
	{
		return std::wstring( 1, (wchar_t)vk );
	}
	UINT scan = MapVirtualKeyW( vk, MAPVK_VK_TO_VSC );
	if( scan )
	{
		wchar_t buf[32] = {};
		if( GetKeyNameTextW( (LONG)( scan << 16 ), buf, 32 ) > 0 )
		{
			return buf;
		}
	}
	return L"?";
}

} // namespace

std::wstring FormatModifiers( UINT modifiers )
{
	std::vector<std::wstring> parts;
	if( modifiers & MOD_CONTROL )
	{
		parts.push_back( L"Ctrl" );
	}
	if( modifiers & MOD_ALT )
	{
		parts.push_back( L"Alt" );
	}
	if( modifiers & MOD_SHIFT )
	{
		parts.push_back( L"Shift" );
	}
	if( modifiers & MOD_WIN )
	{
		parts.push_back( L"Win" );
	}

	std::wstring result;
	for( size_t i = 0; i < parts.size(); ++i )
	{
		if( i > 0 )
		{
			result += L"+";
		}
		result += parts[i];
	}
	return result;
}

std::wstring FormatKey( UINT vk )
{
	return KeyName( vk );
}

std::wstring GetConfigPath()
{
	wchar_t exePath[MAX_PATH] = {};
	DWORD len = GetModuleFileNameW( nullptr, exePath, MAX_PATH );
	if( len == 0 || len == MAX_PATH )
	{
		return L"TinyPin.ini";
	}

	std::wstring path( exePath, len );
	size_t pos = path.find_last_of( L"\\/" );
	if( pos != std::wstring::npos )
	{
		path.resize( pos + 1 );
	}
	return path + L"TinyPin.ini";
}

Config LoadConfig( const std::wstring &path )
{
	Config cfg; // default: Ctrl+Win+T

	DWORD attrs = GetFileAttributesW( path.c_str() );
	if( attrs == INVALID_FILE_ATTRIBUTES )
	{
		// First run: create file with defaults so the user can edit it.
		SaveConfig( path, cfg );
		return cfg;
	}

	wchar_t modBuf[256] = {};
	wchar_t keyBuf[128] = {};
	GetPrivateProfileStringW( L"Hotkey", L"Modifiers", L"", modBuf, 256, path.c_str() );
	GetPrivateProfileStringW( L"Hotkey", L"Key", L"", keyBuf, 128, path.c_str() );

	UINT mods = ParseModifiers( modBuf );
	if( mods != 0 )
	{
		cfg.modifiers = mods;
	}

	UINT vk = ParseKey( keyBuf );
	if( vk != 0 )
	{
		cfg.vk = vk;
	}

	return cfg;
}

void SaveConfig( const std::wstring &path, const Config &cfg )
{
	WritePrivateProfileStringW( L"Hotkey", L"Modifiers", FormatModifiers( cfg.modifiers ).c_str(), path.c_str() );
	WritePrivateProfileStringW( L"Hotkey", L"Key", FormatKey( cfg.vk ).c_str(), path.c_str() );
}
