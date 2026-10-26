#ifndef __HMEDITORCHARCONV_H__
#define __HMEDITORCHARCONV_H__
#include <string>

#ifdef _UNICODE
	#define CHMA2T CHMA2W
#else
	#define CHMA2T CHMA2A
#endif //_UNICODE

#ifdef _UNICODE
	#define CHMW2T CHMW2W
#else
	#define CHMW2T CHMW2A
#endif //_UNICODE

#ifdef _UNICODE
	#define CHMUTF82T CHMUTF82W
#else
	#define CHMUTF82T CHMUTF82A
#endif //_UNICODE
class CHMA2W
{
public:
	CHMA2W(PCSTR psz)
	{
		m_wstr = CA2W(psz);
	}

	operator PWSTR() const
	{
		return (PWSTR)m_wstr.c_str();
	}

	operator PCWSTR() const
	{
		return m_wstr.c_str();
	}

	PWSTR GetValue() const
	{
		return (PWSTR)m_wstr.c_str();
	}

	size_t GetSize() const
	{
		return m_wstr.size();
	}

private:
	std::wstring m_wstr;
};

class CHMW2A
{
public:
	CHMW2A(PCWSTR pwsz)
	{
		m_str = CW2A(pwsz);
	}

	operator PSTR() const
	{
		return (PSTR)m_str.c_str();
	}

	operator PCSTR() const
	{
		return m_str.c_str();
	}

	PSTR GetValue() const
	{
		return (PSTR)m_str.c_str();
	}

	size_t GetSize() const
	{
		return m_str.size();
	}

private:
	std::string m_str;
};

class CHMA2A
{
public:
	CHMA2A(PCSTR psz)
	{
		m_str = psz;
	}

	operator PSTR() const
	{
		return (PSTR)m_str.c_str();
	}

	operator PCSTR() const
	{
		return m_str.c_str();
	}

	PSTR GetValue() const
	{
		return (PSTR)m_str.c_str();
	}

	size_t GetSize() const
	{
		return m_str.size();
	}

private:
	std::string m_str;
};

class CHMW2W
{
public:
	CHMW2W(PCWSTR pwsz)
	{
		m_wstr = pwsz;
	}

	operator PWSTR() const
	{
		return (PWSTR)m_wstr.c_str();
	}

	operator PCWSTR() const
	{
		return m_wstr.c_str();
	}

	PWSTR GetValue() const
	{
		return (PWSTR)m_wstr.c_str();
	}

	size_t GetSize() const
	{
		return m_wstr.size();
	}

private:
	std::wstring m_wstr;
};

class CHMW2UTF8
{
public:
	CHMW2UTF8(PCWSTR pwsz)
	{
		int nRet = WideCharToMultiByte(CP_UTF8, 0, pwsz, -1, NULL, 0, NULL, NULL);
		if (nRet != 0)
		{
			char* pTmp = new char[nRet];
			memset(pTmp, 0, nRet);
			if (pTmp != NULL)
			{
				WideCharToMultiByte(CP_UTF8, 0, pwsz, -1, pTmp, nRet, NULL, NULL);
				m_str = pTmp;
				delete pTmp;
			}
		}
	}

	operator PSTR() const
	{
		return (PSTR)m_str.c_str();
	}

	operator PCSTR() const
	{
		return m_str.c_str();
	}

	PSTR GetValue() const
	{
		return (PSTR)m_str.c_str();
	}

	size_t GetSize() const
	{
		return m_str.size();
	}

private:
	std::string m_str;
};

class CHMUTF82W
{
public:
	CHMUTF82W(PCSTR psz)
	{
		int nRet = MultiByteToWideChar(CP_UTF8, 0, psz, -1, NULL, 0);
		if (nRet != 0)
		{
			wchar_t* pTmp = new wchar_t[nRet];
			memset(pTmp, 0, nRet * sizeof(wchar_t));
			if (pTmp != NULL)
			{
				MultiByteToWideChar(CP_UTF8, 0, psz, -1, pTmp, nRet);
				m_wstr = pTmp;
				delete pTmp;		
			}
		}
	}

	operator PWSTR() const
	{
		return (PWSTR)m_wstr.c_str();
	}

	operator PCWSTR() const
	{
		return m_wstr.c_str();
	}

	PWSTR GetValue() const
	{
		return (PWSTR)m_wstr.c_str();
	}

	size_t GetSize() const
	{
		return m_wstr.size();
	}

private:
	std::wstring m_wstr;
};

class CHMA2UTF8
{
public:
	CHMA2UTF8(PCSTR psz)
	{
		std::wstring wstr = CHMA2W(psz);
		m_str = CHMW2UTF8(wstr.c_str());
	}

	operator PSTR() const
	{
		return (PSTR)m_str.c_str();
	}

	operator PCSTR() const
	{
		return m_str.c_str();
	}

	PSTR GetValue() const
	{
		return (PSTR)m_str.c_str();
	}

	size_t GetSize() const
	{
		return m_str.size();
	}

private:
	std::string m_str;
};

class CHMUTF82A
{
public:
	CHMUTF82A(PCSTR psz)
	{
		std::wstring wstr = CHMUTF82W(psz);
		m_str = CHMW2A(wstr.c_str());
	}

	operator PSTR() const
	{
		return (PSTR)m_str.c_str();
	}

	operator PCSTR() const
	{
		return m_str.c_str();
	}

	PSTR GetValue() const
	{
		return (PSTR)m_str.c_str();
	}

	size_t GetSize() const
	{
		return m_str.size();
	}

private:
	std::string m_str;
};

class CHMToLowerA
{
public:
	char operator()(char& Ch)
	{
		if(Ch >= 'A' && Ch <= 'Z')
		{
			return Ch - 'A' + 'a';
		}
		else 
		{
			return Ch;
		}
	}

};
class CHMToLowerW
{
public:
	wchar_t operator()(wchar_t& Ch)
	{
		if(Ch >= L'A' && Ch <= L'Z')
		{
			return Ch- L'A' + L'a';
		}
		else
		{
			return Ch;
		}
	}

};
class CHMToUpperA
{
public:
	char operator()(char& Ch)
	{
		if(Ch >= 'a' && Ch<= 'z')
		{
			return Ch - 'a' + 'A';
		}
		else
		{
			return Ch;
		}
	}
};
class CHMToUpperW
{
public:
	wchar_t operator()(wchar_t& Ch)
	{
		if(Ch >= L'a' && Ch <= L'z')
		{
			return Ch - L'a' + L'A';
		}
		else
		{
			return Ch;
		}
	}

};

#endif //__HMEDITORCHARCONV_H__