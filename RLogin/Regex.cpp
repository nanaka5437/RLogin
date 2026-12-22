#include "StdAfx.h"
#include <stdarg.h>
#include "RLogin.h"
#include "MainFrm.h"
#include "RLoginDoc.h"
#include "RLoginView.h"
#include "TextRam.h"
#include "Regex.h"

/*******************************************************
	int n, i;
	CRegEx reg;
	CRegExRes res;
	CStringW str = L"0ABCABCDEAAAAAAZ9A0";

	reg.Compile("A+[B-Z]+");
	reg.MatchCharInit();

	for ( n = 0 ; n < str.GetLength() ; n++ ) {
		// 最大一致
		// 0ABCABCDEAAAAAAZ9A0
		//     ^ABC |      |
		//          ^ABCDE |
		//                 ^AAAAAAZ
		if ( reg.MatchChar(str[n], n, &res) && (res.m_Status == REG_MATCH || res.m_Status == REG_MATCHOVER) ) {
			for ( i = 0 ; i < res.GetSize() ; i++ )
				TRACE("%d %d:%s(%d)\n", n, i, res[i].m_Str, res.m_Status);
		}

		// 最小一致
		// 0ABCABCDEAAAAAAZ9A0
		//   ^AB|         |
		//      ^AB       |
		//                ^AAAAAAZ
		if ( reg.MatchChar(str[n], n, &res) ) {
			reg.MatchCharInit();
			for ( i = 0 ; i < res.GetSize() ; i++ )
				TRACE("%d %d:%s(%d)\n", n, i, res[i].m_Str, res.m_Status);
		}

		// 随時一致
		// 0ABCABCDEAAAAAAZ9A0
		//   ^AB          |
		//    ^ABC        |
		//      ^AB       |
		//       ^ABC     |
		//        ^ABCD   |
		//         ^ABCDE |
		//                ^AAAAAAZ
		if ( reg.MatchChar(str[n], n, &res) && res.m_Status != REG_MATCHOVER ) {
			for ( i = 0 ; i < res.GetSize() ; i++ )
				TRACE("%d %d:%s(%d)\n", n, i, res[i].m_Str, res.m_Status);
		}
	}
********************************************************/

//////////////////////////////////////////////////////////////////////
// CStringD

CStringD::CStringD()
{
	Empty();
}
CStringD::CStringD(const CStringD &data, int iFirst, int nCount)
{
	int n;
	int len = (int)data.m_Data.GetSize() - 1;

	Empty();

	if ( iFirst < 0 )
		iFirst = 0;

	if ( nCount < 0 )
		nCount = len - iFirst;

	for ( n = 0 ; n < nCount && iFirst < len ; n++, iFirst++ ) {
		m_Data.InsertAt(n, data.m_Data[iFirst]);
		m_Vs.InsertAt(n, data.m_Vs[iFirst]);
	}
}
CStringD::~CStringD()
{
	m_Data.RemoveAll();
	m_Vs.RemoveAll();
}
CStringD & CStringD::operator += (DCHAR ch)
{
	Insert(GetLength(), ch);
	return *this;
}
CStringD & CStringD::operator += (const CStringD &data)
{
	int n;
	int len = (int)data.m_Data.GetSize() - 1;
	int idx = GetLength();

	for ( n = 0 ; n < len ; n++, idx++ ) {
		m_Data.InsertAt(idx, data.m_Data[n]);
		m_Vs.InsertAt(idx, data.m_Vs[n]);
	}
	return *this;
}
CStringD &CStringD::operator += (LPCWSTR str)
{
	DCHAR ch;

	while ( *str != L'\0' ) {
		//           1101 10** **** ****	U+D800 - U+DBFF	上位サロゲート
		//	         1101 11xx xxxx xxxx	U+DC00 - U+DFFF	下位サロゲート
		// 000? **** **** **xx xxxx xxxx	U+010000 - U+10FFFF 21 bit
		if ( (str[0] & 0xFC00) == 0xD800 && (str[1] & 0xFC00) == 0xDC00 ) {
			ch = (((str[0] & 0x03FF) << 10) | (str[1] & 0x3FF)) + 0x10000L;
			str += 2;
		} else
			ch = *(str++);

		*this += ch;
	}
	return *this;
}
CStringD &CStringD::operator += (LPCDSTR str)
{
	while ( *str != 0 )
		*this += *(str++);
	return *this;
}
LPCWSTR CStringD::WStr(CStringW &str)
{
	int n;
	int len = GetLength();
	DCHAR ch;

	str.Empty();
	for ( n = 0 ; n < len ; n++ ) {
		ch = m_Data[n];

		if ( IsRegSpChar(ch) )
			continue;

		if ( (ch & 0xFFFF0000) != 0 ) {
			// 000? **** **** **xx xxxx xxxx	U+010000 - U+10FFFF 21 bit
			//           1101 10** **** ****	U+D800 - U+DBFF	上位サロゲート
			//	         1101 11xx xxxx xxxx	U+DC00 - U+DFFF	下位サロゲート
			ch -= 0x10000;
			str += (WCHAR)((ch >> 10)    | 0xD800);
			str += (WCHAR)((ch & 0x03FF) | 0xDC00);
		} else
			str += (WCHAR)(ch);

		ch = m_Vs[n];
		if ( (ch & 0xFFFF0000) != 0 ) {
			ch -= 0x10000;
			str += (WCHAR)((ch >> 10)    | 0xD800);
			str += (WCHAR)((ch & 0x03FF) | 0xDC00);
		} else if ( ch != 0 )
			str += (WCHAR)(ch);
	}
	return str;
}
LPCWSTR CStringD::GetAt(int idx)
{
	DCHAR ch;

	m_Work.Empty();

	if ( idx >= GetLength() )
		return m_Work;

	ch = m_Data[idx];

	if ( IsRegSpChar(ch) )
		return m_Work;

	if ( (ch & 0xFFFF0000) != 0 ) {
		// 000? **** **** **xx xxxx xxxx	U+010000 - U+10FFFF 21 bit
		//           1101 10** **** ****	U+D800 - U+DBFF	上位サロゲート
		//	         1101 11xx xxxx xxxx	U+DC00 - U+DFFF	下位サロゲート
		ch -= 0x10000;
		m_Work += (WCHAR)((ch >> 10)    | 0xD800);
		m_Work += (WCHAR)((ch & 0x03FF) | 0xDC00);
	} else
		m_Work += (WCHAR)(ch);

	ch = m_Vs[idx];
	if ( (ch & 0xFFFF0000) != 0 ) {
		ch -= 0x10000;
		m_Work += (WCHAR)((ch >> 10)    | 0xD800);
		m_Work += (WCHAR)((ch & 0x03FF) | 0xDC00);
	} else if ( ch != 0 )
		m_Work += (WCHAR)(ch);

	return m_Work;
}
int CStringD::ReverseFind(DCHAR ch)
{
	int len = GetLength();

	while ( --len >= 0 ) {
		if ( m_Data[len] == ch )
			return len;
	}
	return (-1);
}
int CStringD::Find(DCHAR ch, int iStart)
{
	int len = GetLength();

	while ( iStart < len ) {
		if ( m_Data[iStart] == ch )
			return iStart;
		iStart++;
	}
	return (-1);
}
int CStringD::Find(LPCDSTR str, int iStart)
{
	int n;
	LPCDSTR p, s;

	while ( (n = Find(*str, iStart)) >= 0 ) {
		p = m_Data.GetData() + n;
		for ( s = str ; *s != 0 ; ) {
			if ( *(s++) != *(p++) )
				break;
		}
		if ( *s == 0 )
			return n;
		iStart = n + 1;
	}
	return (-1);
}
int CStringD::Compare(LPCDSTR str)
{
	LPCDSTR p = m_Data.GetData();

	for ( ; ; ) {
		if ( *p != *str )
			return (*p > *str ? (1) : (-1));
		if ( *p == 0 )
			break;
		p++;
		str++;
	}
	return 0;
}
int CStringD::Insert(int iIndex, DCHAR ch)
{
	int len = GetLength();

	if ( iIndex < 0 )
		iIndex = 0;
	else if ( iIndex > len )
		iIndex = len;

	// VARIATION SELECTOR
	// U+180B - U+180D or U+FE00 - U+FE0F or U+E0100 - U+E01EF
	if ( (ch >= 0x180B && ch <= 0x180D) || (ch >= 0xFE00 && ch <= 0xFE0F) || (ch >= 0xE0100 && ch <= 0xE01EF) ) {
		if ( iIndex > 0 )
			m_Vs[iIndex - 1] = ch;
		return len;
	}

	m_Data.InsertAt(iIndex, ch);
	m_Vs.InsertAt(iIndex, (DWORD)0);

	return GetLength();
}
int CStringD::Insert(int iIndex, const CStringD &data)
{
	int n;
	int len = GetLength();

	if ( iIndex > len )
		iIndex = len;

	len = (int)data.m_Data.GetSize() - 1;
	for ( n = 0 ; n < len ; n++, iIndex++ ) {
		m_Data.InsertAt(iIndex, data.m_Data[n]);
		m_Vs.InsertAt(iIndex, data.m_Vs[n]);
	}

	return GetLength();
}
int CStringD::Delete(int iIndex, int nCount)
{
	int len = GetLength();

	if ( iIndex >= len )
		return len;
	if ( (iIndex + nCount) > len )
		nCount = len - iIndex;

	m_Data.RemoveAt(iIndex, nCount);
	m_Vs.RemoveAt(iIndex, nCount);

	return GetLength();
}
void CStringD::Format(LPCWSTR str, ...)
{
	CStringW tmp;
	va_list arg;
	va_start(arg, str);
	tmp.FormatV(str, arg);
	*this = tmp;
	va_end(arg);
}
void CStringD::Nomalize()
{
	int n;
	int len = GetLength();
	DWORD ch;

	for ( n = 0 ; n < (len - 1) ; ) {
		if ( (ch = CTextRam::UCS2toUCS4(CTextRam::UnicodeNomal(CTextRam::UCS4toUCS2(m_Data[n]), CTextRam::UCS4toUCS2(m_Data[n + 1])))) != 0 ) {
			m_Data[n] = ch;
			Delete(n + 1);
			len--;
		} else
			n++;
	}
}

//////////////////////////////////////////////////////////////////////
// CRegExIdx

const CRegExIdx & CRegExIdx::operator = (CRegExIdx &data)
{
	RemoveAll();
	for ( int n = 0 ; n < data.GetSize() ; n++ )
		Add(data[n]);
	return *this;
}

//////////////////////////////////////////////////////////////////////
// CRegExNode

CRegExNode::CRegExNode(void)
{
	m_Left  = NULL;
	m_Right = NULL;
	m_List  = NULL;

	m_Type  = RGE_NONE;
	m_SChar = 0;
	m_EChar = (-1);
	m_Map   = NULL;
}
CRegExNode::~CRegExNode(void)
{
	if ( m_Map != NULL )
		delete [] m_Map;
}
const CRegExNode & CRegExNode::operator = (CRegExNode &data)
{
	m_Type  = data.m_Type;
	m_SChar = data.m_SChar;
	m_EChar = data.m_EChar;
	if ( m_Map != NULL )
		delete [] m_Map;
	m_Map = NULL;
	if ( data.m_Map != NULL ) {
		m_Map = new DWORD[REG_MAPARRAY];
		memcpy(m_Map, data.m_Map, REG_MAPBYTE);
	}
	return *this;
}

//////////////////////////////////////////////////////////////////////
// CRegExQue

CRegExQue::CRegExQue(void)
{
	m_Next = NULL;
	m_List = NULL;

	m_Node = NULL;
	m_Work = NULL;
	m_Flag = 0;
}
CRegExQue::~CRegExQue(void)
{
}

//////////////////////////////////////////////////////////////////////
// CRegExArg

CRegExArg::CRegExArg()
{
	m_SPos = 0;
	m_EPos = 0;
	m_Str.Empty();

	m_Del = TRUE;
	m_Done = FALSE;
	m_FrArg.RemoveAll();
	m_BkArg.RemoveAll();
	m_Flag = 0;
}
const CRegExArg & CRegExArg::operator = (CRegExArg &data)
{
	m_SPos = data.m_SPos;
	m_EPos = data.m_EPos;
	m_Str  = data.m_Str;
	m_Del  = data.m_Del;
	return *this;
}

//////////////////////////////////////////////////////////////////////
// CRegExRes

const CRegExRes & CRegExRes::operator = (CRegExRes &data)
{
	m_Data.RemoveAll();
	for ( int n = 0 ; n < data.GetSize() ; n++ ) {
		if ( !data.m_Data[n].m_Del )
			m_Data.Add(data.m_Data[n]);
	}
	m_Idx = data.m_Idx;
	m_Str = data.m_Str;
	return *this;
}
void CRegExRes::Clear()
{
	for ( int n = 0 ; n < m_Data.GetSize() ; n++ ) {
		m_Data[n].m_SPos = m_Data[n].m_EPos = 0;
		m_Data[n].m_Str.Empty();
		m_Data[n].m_Del = TRUE;
		m_Data[n].m_Done = FALSE;
		m_Data[n].m_FrArg.RemoveAll();
		m_Data[n].m_BkArg.RemoveAll();
	}
}

//////////////////////////////////////////////////////////////////////
// CRegExWork

CRegExWork::CRegExWork()
{
	m_Next = NULL;
	m_List = NULL;

	m_Pos = 0;
	m_Seq = 0;
	m_Die = FALSE;
	m_DupDone = FALSE;
	m_Loop = 0;
}
CRegExWork::~CRegExWork(void)
{
}

//////////////////////////////////////////////////////////////////////
// CRegEx

CRegEx::CRegEx()
{
	Init(REG_FLAG_REGEX | REG_FLAG_ESCCHAR);
}
CRegEx::CRegEx(int CompleFlag)
{
	Init(CompleFlag);
}
CRegEx::~CRegEx()
{
	CRegExNode *np;
	CRegExQue *qp;
	CRegExWork *wp;
	COMPSTRBUF *cp;

	while ( (np = m_NodeTop) != NULL ) {
		m_NodeTop = np->m_List;
		delete [] np;
	}

	while ( (qp = m_QueTop) != NULL ) {
		m_QueTop = qp->m_List;
		delete [] qp;
	}

	while ( (wp = m_WorkTop) != NULL ) {
		m_WorkTop = wp->m_List;
		delete [] wp;
	}

	while ( (cp = m_CompStrBuf) != NULL ) {
		m_CompStrBuf = cp->m_Next;
		delete cp;
	}
}

void CRegEx::Init(int CompleFlag)
{
	m_NodeTop = m_NodeFree = m_NodeHead = NULL;
	m_QueTop  = m_QueFree  = NULL;
	m_QueHead[0] = m_QueHead[1] = m_QueHead[2] = NULL;
	m_WorkTop = m_WorkFree = m_WorkHead = NULL;
	m_WorkSeq = 0;
	m_CompStrBuf = NULL;
	m_ErrMsg.Empty();
	m_CompleFlag = CompleFlag;
	m_Arg = m_Count = 0;
	m_bTrack = FALSE;
	TrackInit();
}
void CRegEx::InitChar(LPCTSTR str)
{
	COMPSTRBUF *cp = new COMPSTRBUF;

	cp->m_Next = m_CompStrBuf;
	m_CompStrBuf = cp;

	cp->m_Patan = TstrToUni(str);
	cp->m_SaveCh = 0;
	cp->m_Pos = 0;
}
void CRegEx::EndofChar()
{
	COMPSTRBUF *cp;

	if ( (cp = m_CompStrBuf) != NULL ) {
		m_CompStrBuf = cp->m_Next;
		delete cp;
	}
}
DCHAR CRegEx::GetChar()
{
	if ( m_CompStrBuf == NULL )
		return EOF;

	if ( m_CompStrBuf->m_SaveCh != 0 ) {
		DCHAR ch = m_CompStrBuf->m_SaveCh;
		m_CompStrBuf->m_SaveCh = 0;
		return ch;
	}

	if ( m_CompStrBuf->m_Pos >= m_CompStrBuf->m_Patan.GetLength() )
		return EOF;

	return m_CompStrBuf->m_Patan[m_CompStrBuf->m_Pos++];
}
void CRegEx::UnGetChar(DCHAR ch)
{
	if ( m_CompStrBuf != NULL )
		m_CompStrBuf->m_SaveCh = ch;
}

CRegExNode *CRegEx::AllocNode(enum RegCmdType type)
{
	int n;
	CRegExNode *np;

	if ( m_NodeFree == NULL ) {
		np = new CRegExNode[REG_TABMEM_SIZE];
		np->m_List = m_NodeTop;
		m_NodeTop = np;
		for ( n = 0 ; n < REG_TABMEM_SIZE ; n++ ) {
			np->m_Left = m_NodeFree;
			m_NodeFree = np++;
		}
	}

	np = m_NodeFree;
	m_NodeFree = np->m_Left;
	np->m_Type = type;
	np->m_Left = np->m_Right = NULL;
	return np;
}
void CRegEx::FreeNode(CRegExNode *np)
{
	np->m_Left = m_NodeFree;
	m_NodeFree = np;
}
void CRegEx::RemoveAllNode()
{
	CRegExNode *np;

	while ( (np = m_NodeTop) != NULL ) {
		m_NodeTop = np->m_List;
		delete [] np;
	}

	m_NodeFree = m_NodeHead = NULL;
}

DCHAR CRegEx::CompileEscape(DCHAR ch)
{
	int n;
	DCHAR val = 0;

	if ( ch == EOF )
		return ch;
	else if ( ch == L'u' || ch == L'U' ) {
		for ( n = 0 ; (ch = GetChar()) != EOF && n < 6 ; n++ ) {
			if ( ch >= L'0' && ch <= L'9' )
				val = val * 16 + (ch - L'0');
			else if ( ch >= L'a' && ch <= L'f' )
				val = val * 16 + (ch - L'a' + 10);
			else if ( ch >= L'A' && ch <= L'F' )
				val = val * 16 + (ch - L'A' + 10);
			else
				break;
		}
		UnGetChar(ch);
	} else if ( ch == L'x' || ch == L'X' ) {
		for ( n = 0 ; (ch = GetChar()) != EOF && n < 2 ; n++ ) {
			if ( ch >= L'0' && ch <= L'9' )
				val = val * 16 + (ch - L'0');
			else if ( ch >= L'a' && ch <= L'f' )
				val = val * 16 + (ch - L'a' + 10);
			else if ( ch >= L'A' && ch <= L'F' )
				val = val * 16 + (ch - L'A' + 10);
			else
				break;
		}
		UnGetChar(ch);
	} else if ( ch == L'o' || ch == L'O' ) {
		for ( n = 0 ; (ch = GetChar()) != EOF && n < 8 ; n++ ) {
			if ( ch >= L'0' && ch <= L'7' )
				val = val * 8 + (ch - L'0');
			else
				break;
		}
		UnGetChar(ch);
	} else if ( ch >= L'0' && ch <= L'7' ) {
		val = ch - L'0';
		for ( n = 0 ; (ch = GetChar()) != EOF && n < 2 ; n++ ) {
			if ( ch >= L'0' && ch <= L'7' )
				val = val * 8 + (ch - L'0');
			else
				break;
		}
		UnGetChar(ch);
	} else if ( ch == L'c' || ch == L'C' ) {
		if ( (ch = GetChar()) == L'-' )
			ch = GetChar();

		if ( ch >= L'\x20' && ch <= '\x3F' )
			val = ch - L'\x20';
		else if ( ch >= L'\x40' && ch <= '\x5F' )
			val = ch - L'\x40';
		else if ( ch >= L'\x60' && ch <= '\x7F' )
			val = ch - L'\x60';
		else 
			throw _T("RegEx syntax error\n\\c-? out of range character use \"@ABC...\"");
	} else {
		switch(ch) {
		case L'a': val = L'\x07'; break;
		case L'b': val = L'\x08'; break;
		case L't': val = L'\x09'; break;
		case L'n': val = L'\x0A'; break;
		case L'v': val = L'\x0B'; break;
		case L'f': val = L'\x0C'; break;
		case L'r': val = L'\x0D'; break;
		case L'e': val = L'\x1B'; break;
		default: val = ch; break;
		}
	}
	return val;
}
CRegExNode *CRegEx::CompileExtChar(DCHAR ch, CRegExNode *rp)
{
	DCHAR nx;

	switch(ch) {
	case L'd':
		rp->m_Left = AllocNode(RGE_RANGECHAR);
		rp = rp->m_Left;
		rp->m_SChar = L'0';
		rp->m_EChar = L'9';
		break;
	case L'D':
		rp->m_Left = AllocNode(RGE_NEGCHAR);
		rp = rp->m_Left;
		rp->m_SChar = L'0';
		rp->m_EChar = L'9';
		break;

	case L's':
		rp->m_Left = AllocNode(RGE_RANGECHAR);
		rp = rp->m_Left;
		rp->m_SChar = L'\0';
		rp->m_EChar = L' ';
		break;
	case L'S':
		rp->m_Left = AllocNode(RGE_NEGCHAR);
		rp = rp->m_Left;
		rp->m_SChar = L'\0';
		rp->m_EChar = L' ';
		break;

	case L'h':
		rp = CompleInline(rp, _T("[0-9a-fA-F]"));
		break;
	case L'H':
		rp = CompleInline(rp, _T("[^0-9a-fA-F]"));
		break;

	case L'w':
		rp = CompleInline(rp, _T("[A-Za-z0-9_]"));
		break;
	case L'W':
		rp = CompleInline(rp, _T("[^A-Za-z0-9_]"));
		break;

	case L'y':
		rp = CompleInline(rp, _T("^|\\s+"));
		break;
	case L'Y':
		rp = CompleInline(rp, _T("$|\\S+"));
		break;

	case L'A':
		rp = CompleInline(rp, _T("^|(?<=\\s+)"));
		break;
	case L'Z':
		rp = CompleInline(rp, _T("$|(?=\\s+)"));
		break;
	case L'z':
		rp = CompleInline(rp, _T("(?=\\s+)"));
		break;

	case L'u': case L'U':
	case L'x': case L'X':
	case L'o': case L'O':
		if ( (nx = GetChar()) == L'{' ) {
			for ( ; ; ) {
				nx = CompileEscape(ch);
				rp->m_Left = AllocNode(RGE_RANGECHAR);
				rp = rp->m_Left;
				rp->m_SChar = rp->m_EChar = nx;

				if ( (nx = GetChar()) == EOF )
					throw _T("RegEx syntax error\n{... no end to character list \"}\"");
				else if ( nx == L'}' )
					break;
				else if ( nx > L' ' )
					throw _T("RegEx syntax error\n{0...} character list overflow ?");
			}
		} else {
			UnGetChar(nx);
			return NULL;
		}
		break;

	default:
		return NULL;
	}

	return rp;
}
void CRegEx::CompileReverse(CRegExNode *rp)
{
	if ( rp == NULL )
		return;

	switch(rp->m_Type) {
	case RGE_BRANCHES:
		CompileReverse(rp->m_Right);
		break;

	case RGE_LINETOP:
		rp->m_Type = RGE_NEGTOP;
		break;
	case RGE_NEGTOP:
		rp->m_Type = RGE_LINETOP;
		break;
	case RGE_LINEBTM:
		rp->m_Type = RGE_NEGBTM;
		break;
	case RGE_NEGBTM:
		rp->m_Type = RGE_LINEBTM;
		break;

	case RGE_CHKMAP:
		rp->m_Type = RGE_NEGMAP;
		break;
	case RGE_NEGMAP:
		rp->m_Type = RGE_CHKMAP;
		break;
	case RGE_RANGECHAR:
		rp->m_Type = RGE_NEGCHAR;
		break;
	case RGE_NEGCHAR:
		rp->m_Type = RGE_RANGECHAR;
		break;
	}

	CompileReverse(rp->m_Left);
}
CRegExNode *CRegEx::AddRange(CRegExNode *tp, enum RegCmdType type, DCHAR sch, DCHAR ech)
{
	tp->m_Right = AllocNode(type);
	tp = tp->m_Right;
	tp->m_SChar = sch;
	tp->m_EChar = ech;
	return tp;
}
CRegExNode *CRegEx::CompileRange(CRegExNode *rp)
{
	int n, top;
	BOOL bExt;
	DCHAR ch, ext;
	enum RegCmdType type = RGE_RANGECHAR;
	int count = 0;
	CRegExNode tmp, *tp, *np, *ap, *bp = NULL;
	DCHAR nch = 0xFFFF;
	DCHAR mch = 0x0000;

	if ( (ch = GetChar()) == '^' )
		type = RGE_NEGCHAR;
	else
		UnGetChar(ch);

	tp = &tmp;
	tmp.m_Left  = NULL;
	tmp.m_Right = NULL;

	while ( (ch = GetChar()) != EOF && ch != L']' ) {
		if ( ch == L'\\' ) {
			if ( (ch = GetChar()) == EOF )
				break;
			// -(a)-[n]-+
			//   +--[n]-(b)-
			ext = ch;
			ap = AllocNode(RGE_BRANCHES);
			ap->m_Right = tmp.m_Left;
			if ( (np = CompileExtChar(ch, ap)) != NULL ) {
				// One character belongs to the list of this class
				if ( ext == L'd' || ext == L'D' || ext == L's' || ext == L'S' || ext == L'h' || ext == L'H' || ext == L'w' || ext == L'W' ) {
					// Beyond ASCII all or none of them
					for ( n = 0, top = (-1) ; n <= 0x80 ; n++ ) {
						bExt = TrackCheckChar(np, (DCHAR)n, 0);
						if ( bExt && top < 0 )
							top = n;
						if ( top >= 0 && (!bExt || n == 0x80) ) {
							ch = (bExt ? (REGSPCHAR_LINETOP - 1) : (DCHAR)(n - 1));
							tp = AddRange(tp, type, (DCHAR)top, ch);
							count++;
							if ( (DCHAR)top < nch )
								nch = (DCHAR)top;
							if ( ch > mch )
								mch = ch;
							top = (-1);
						}
					}
					FreeNode(ap);
					continue;
				} else if ( np == ap->m_Left && np->m_Type == RGE_RANGECHAR && np->m_Right == NULL ) {
					ch = np->m_SChar;
					tp = AddRange(tp, type, ch, ch);
					count++;
					if ( ch < nch )
						nch = ch;
					if ( ch > mch )
						mch = ch;
					FreeNode(ap);
					continue;
				}
				if ( bp == NULL )
					bp = AllocNode(RGE_BRANCHES);
				np->m_Left = bp;
				tmp.m_Left = ap;
				if ( type == RGE_NEGCHAR )
					CompileReverse(ap->m_Left);
				continue;
			} else {
				FreeNode(ap);
				if ( (ch = CompileEscape(ch)) == EOF )
					break;
			}
		} else if ( ch == L'-' ) {
			UnGetChar(ch);
			ch = 0;
		}

		count++;
		tp->m_Right = AllocNode(type);
		tp = tp->m_Right;
		tp->m_SChar = tp->m_EChar = ch;

		if ( ch < nch )
			nch = ch;
		if ( ch > mch )
			mch = ch;

		if ( (ch = GetChar()) == L'-' ) {
			if ( (ch = GetChar()) != EOF && ch != L']' ) {
				if ( ch == L'\\' ) {
					if ( (ch = GetChar()) == EOF )
						break;
					if ( (np = CompileExtChar(ch, tp)) != NULL )
						throw _T("RegEx syntax error\n[-\\? only one character");
					else if ( (ch = CompileEscape(ch)) == EOF )
						break;
				}
			} else {
				UnGetChar(ch);
				ch = UNICODE_MAX;
			}

			if ( tp->m_SChar > ch )
				tp->m_SChar = ch;
			else
				tp->m_EChar = ch;

			if ( ch < nch )
				nch = ch;
			if ( ch > mch )
				mch = ch;

		} else
			UnGetChar(ch);
	}

	if ( ch != L']' )
		throw _T("RegEx syntax error\n[... no end to character list \"]\"");

	if ( tmp.m_Right != NULL && (mch - nch) < REG_MAPSIZE && count > 2 ) {
		np = AllocNode(type == RGE_RANGECHAR ? RGE_CHKMAP : RGE_NEGMAP);
		np->m_SChar = nch;
		np->m_EChar = mch;
		np->m_Map = new DWORD[REG_MAPARRAY];
		memset(np->m_Map, 0, REG_MAPBYTE);

		for ( tp = tmp.m_Right ; tp != NULL ; tp = tp->m_Right ) {
			for ( ch = tp->m_SChar ; ch <= tp->m_EChar ; ch++ )
				np->m_Map[(ch - nch) / REG_MAPBITS] |= (1 << ((ch - nch) % REG_MAPBITS));
		}

		while ( (tp = tmp.m_Right) != NULL ) {
			tmp.m_Right = tp->m_Right;
			FreeNode(tp);
		}

		tmp.m_Right = np;
	}

	if ( tmp.m_Left != NULL ) {
		// -(a)-[t]-+
		//   +--[n]-(b)-
		if ( tmp.m_Right != NULL ) {
			ap = AllocNode(RGE_BRANCHES);
			ap->m_Right = tmp.m_Left;
			ap->m_Left = tmp.m_Right;
			tmp.m_Right->m_Left = bp;
			tmp.m_Left = ap;
		}
		rp->m_Left = tmp.m_Left;
		rp = bp;
	} else {
		rp->m_Left = tmp.m_Right;
		rp = rp->m_Left;
	}

	return rp;
}
CRegExNode *CRegEx::CompileSub(DCHAR endc, enum RegCmdType CaseType)
{
	int n;
	int min, max;
	DCHAR ch, nx;
	CRegExNode tmp;
	CRegExNode *lp, *rp, *tp, *np;
	int noMore;

	rp = &tmp;
	lp = NULL;
	rp->m_Left = NULL;

	// (?i) or (?-i) of an alternative before this one
	if ( CaseType != RGE_NONE ) {
		rp->m_Left = AllocNode(CaseType);
		rp = rp->m_Left;
	}

	while ( (ch = GetChar()) != EOF && ch != endc ) {
		switch(ch) {
		case L'[':
			if ( (tp = CompileRange(rp)) == NULL )
				break;
			lp = rp;
			rp = tp;
			break;

		case L'\\':
			if ( (ch = GetChar()) == EOF )
				break;
			if ( ch >= L'1' && ch <= L'9' ) {
				// A single digit is a back reference if there is such a group
				nx = GetChar();
				UnGetChar(nx);
				if ( (int)(ch - L'0') <= (int)m_CapArg.GetSize() && !(nx >= L'0' && nx <= L'7') ) {
					lp = rp;
					rp->m_Left = AllocNode(RGE_BACKREF);
					rp = rp->m_Left;
					rp->m_SChar = m_CapArg[ch - L'1'];
					m_bTrack = TRUE;
					break;
				}
			}
			if ( (tp = CompileExtChar(ch, rp)) != NULL ) {
				lp = rp;
				rp = tp;
			} else {
				ch = CompileEscape(ch);
				goto CHARMATCH;
			}
			break;

		case L'.':
		    lp = rp;
			rp->m_Left = AllocNode(RGE_NEGCHAR);
			rp = rp->m_Left;
			rp->m_SChar = 0x0A;
			rp->m_EChar = 0x0A;
			rp->m_Right = AllocNode(RGE_NEGCHAR);
			rp->m_Right->m_SChar = 0x0D;
			rp->m_Right->m_EChar = 0x0D;
			break;

		case L'^':
			// -(s)-(^)-(e)-
		    lp = NULL;
			rp->m_Left = AllocNode(RGE_GROUPSTART);
			rp->m_Left->m_EChar = m_Arg++;
			rp->m_Left->m_Left = AllocNode(RGE_LINETOP);
			rp->m_Left->m_Left->m_Left = AllocNode(RGE_GROUPEND);
			rp->m_Left->m_Left->m_Left->m_EChar = REG_BLOCK_LEFT;
			rp->m_Left->m_Left->m_Left->m_SChar = m_ArgStack.GetHead();
			rp->m_Left->m_Right = rp->m_Left->m_Left->m_Left;
			rp->m_Left->m_Left->m_Left->m_Right = rp->m_Left;
			rp = rp->m_Left->m_Left->m_Left;
			break;
		case L'$':
			// -(s)-($)-(e)-
		    lp = NULL;
			rp->m_Left = AllocNode(RGE_GROUPSTART);
			rp->m_Left->m_EChar = m_Arg++;
			rp->m_Left->m_Left = AllocNode(RGE_LINEBTM);
			rp->m_Left->m_Left->m_Left = AllocNode(RGE_GROUPEND);
			rp->m_Left->m_Left->m_Left->m_EChar = REG_BLOCK_RIGHT;
			rp->m_Left->m_Left->m_Left->m_SChar = m_ArgStack.GetHead();
			rp->m_Left->m_Right = rp->m_Left->m_Left->m_Left;
			rp->m_Left->m_Left->m_Left->m_Right = rp->m_Left;
			rp = rp->m_Left->m_Left->m_Left;
			break;

		case L'*':
			if ( lp == NULL )
				goto CHARMATCH;
			min = 0;
			max = REG_MAXREP;
			goto REPENT;
		case L'+':
			if ( lp == NULL )
				goto CHARMATCH;
			min = 1;
			max = REG_MAXREP;
			goto REPENT;
		case L'?':
			if ( lp == NULL )
				goto CHARMATCH;
			min = 0;
			max = 1;
			goto REPENT;

		case L'{':
			if ( lp == NULL )
				goto CHARMATCH;
			min = 0;
			while ( (ch = GetChar()) >= L'0' && ch <= L'9' )
				min = min * 10 + (ch - L'0');
			max = min;
			if ( ch == L',' ) {
				if ( (ch = GetChar()) >= L'0' && ch <= L'9' ) {
					max = ch - L'0';
					while ( (ch = GetChar()) >= L'0' && ch <= L'9' )
						max = max * 10 + (ch - L'0');
				} else
					max = REG_MAXREP;
			}
			if ( ch != L'}' )
				throw _T("RegEx syntax error\n{... no end to character list \"}\"");

		REPENT:
			nx = GetChar();
			if ( nx == L'?' )
				noMore = 1;
			else if ( nx == L'+' )
				noMore = 2;
			else {
				UnGetChar(nx);
				noMore = 0;
			}

			if ( min > REG_MAXREP )
				min = REG_MAXREP;
			if ( max > REG_MAXREP )
				max = REG_MAXREP;

			if ( min > max ) {
				n = min; min = max; max = n;
				noMore = 2;
			}

			tp = AllocNode(RGE_LOOPSTART);
			np = AllocNode(RGE_BRANCHES);
			if ( noMore == 1 ) {
				//   +-------------->+
				// -(n)-(?)-[a]-(x)-(b)-
				//       +<------+
				tp->m_Left = AllocNode(RGE_LOOPSHORT);
				tp->m_Left->m_EChar = m_ArgStack.GetHead();
				tp->m_Left->m_Left = lp->m_Left;
				lp->m_Left = tp;
			} else if ( noMore == 2 ) {
				//   +------------------>+
				// -(n)-(+)-[a]-(+)-(x)-(b)-
				//       +<----------+
				tp->m_Left = AllocNode(RGE_GREEDSTART);
				tp->m_Left->m_Left = lp->m_Left;
				lp->m_Left = tp;
				rp->m_Left = AllocNode(RGE_GREEDEND);
				rp = rp->m_Left;
			} else {
				//   +---------->+
				// -(n)-[a]-(x)-(b)-
				//       +<--+
				tp->m_Left = lp->m_Left;
				lp->m_Left = tp;
			}
			tp->m_SChar = m_Count++;
			tp->m_EChar = min;
			tp->m_Right = np;
			rp->m_Left = AllocNode(RGE_LOOPEND);
			rp = rp->m_Left;
			rp->m_SChar = tp->m_SChar;
			rp->m_EChar = (min << 16) | max;
			rp->m_Left = np;
			rp->m_Right = tp->m_Left;
			rp = np;
			lp = NULL;
			break;

		case L'(':
			n = 0000;
			if ( (ch = GetChar()) == L'?' ) {
				if ( (ch = GetChar()) == L'i' ) {
					if ( (ch = GetChar()) == L')' ) {
						lp = NULL;
						CaseType = RGE_NOCASE;
						rp->m_Left = AllocNode(RGE_NOCASE);
						rp = rp->m_Left;
						break;
					}
					n |= 0100;
				} else if ( ch == L'-' ) {
					if ( (ch = GetChar()) != L'i' )
						throw _T("RegEx syntax error\n((?-... this suppert character \"i\"");
					if ( (ch = GetChar()) == L')' ) {
						lp = NULL;
						CaseType = RGE_CASE;
						rp->m_Left = AllocNode(RGE_CASE);
						rp = rp->m_Left;
						break;
					}
					n |= 0200;
				} else if ( ch == L'#' ) {
					while ( (ch = GetChar()) != L')' ) {
						if ( ch == EOF )
							throw _T("RegEx syntax error\n(?#... no end to character \")\"");
					}
					break;
				}

				if ( ch == L':' ) {
					n |= 020;
				} else if ( ch == L'>' ) {
					n |= 040;
				} else {
					if ( ch == L'<' ) {
						n |= 010;
						ch = GetChar();
					}
					if ( ch == L'=' )
						n |= 001;
					else if ( ch == L'!' )
						n |= 002;
					else {
						n &= ~010;
						UnGetChar(ch);
					}
				}
			} else
				UnGetChar(ch);
			//   +<----->+
			// -(s)-[a]-(e)-
			lp = rp;
			if ( (rp->m_Left = AllocNode(RGE_GROUPSTART)) == NULL )
				break;
			rp->m_Left->m_EChar = m_Arg++;
			if ( (n & 033) == 0 )
				m_CapArg.Add(rp->m_Left->m_EChar);
			// Not for the inline patterns, which are expanded to a lookaround too
			if ( (n & 003) != 0 && m_CompStrBuf->m_Next == NULL )
				m_bTrack = TRUE;
			m_ArgStack.AddHead(rp->m_Left->m_EChar);
			switch(n & 0700) {
			case 0100:	// (?i...)
				rp->m_Left->m_Left = AllocNode(RGE_NOCASE);
				rp = rp->m_Left;
				break;
			case 0200:	// (?-i...)
				rp->m_Left->m_Left = AllocNode(RGE_CASE);
				rp = rp->m_Left;
				break;
			}
			rp->m_Left->m_Left = CompileSub(')');
		    while ( rp->m_Left != NULL )
				rp = rp->m_Left;
			m_ArgStack.RemoveHead();
			rp->m_Left = AllocNode(RGE_GROUPEND);
			switch(n & 0077) {
			case 001:	// ...(?=...)
				rp->m_Left->m_EChar = REG_BLOCK_RIGHT;
				break;
			case 002:	// ...(?!...)
				rp->m_Left->m_EChar = REG_BLOCK_NEGRIGHT;
				break;
			case 011:	// (?<=...)...
				rp->m_Left->m_EChar = REG_BLOCK_LEFT;
				break;
			case 012:	// (?<!...)...
				rp->m_Left->m_EChar = REG_BLOCK_NEGLEFT;
				break;
			case 020:	// (?:...)
				rp->m_Left->m_EChar = REG_BLOCK_NONE;
				break;
			case 040:	// (?>...)
				//   +<------------->+
				// -(s)-(+)-[a]-(+)-(e)-
				rp->m_Left->m_EChar = REG_BLOCK_STD;
				tp = AllocNode(RGE_GREEDSTART);
				np = AllocNode(RGE_GREEDEND);
				tp->m_Left = lp->m_Left->m_Left;
				lp->m_Left->m_Left = tp;
				np->m_Left = rp->m_Left;
				rp->m_Left = np;
				rp = np;
				break;
			default:
				rp->m_Left->m_EChar = REG_BLOCK_STD;
				break;
			}
			rp = rp->m_Left;
			rp->m_SChar = m_ArgStack.GetHead();
			rp->m_Right = lp->m_Left;
			lp->m_Left->m_Right = rp;
			break;

		case L'|':
			// -(b)-[c]-(b)-
			//   +- [a] -+
			tp = AllocNode(RGE_BRANCHES);
			np = AllocNode(RGE_BRANCHES);
			if ( tmp.m_Left != NULL ) {
				tp->m_Right = tmp.m_Left;
				rp->m_Left = np;
			} else
				tp->m_Right = np;
			tmp.m_Left = tp;
			tp->m_Left = CompileSub(endc, CaseType);		// the rest, including endc
			while ( tp->m_Left != NULL )
				tp = tp->m_Left;
			tp->m_Left = np;
			return tmp.m_Left;

		CHARMATCH:
		default:
		    lp = rp;
			rp->m_Left = AllocNode(RGE_RANGECHAR);
			rp = rp->m_Left;
		    rp->m_SChar = rp->m_EChar = ch;
			break;
		}
	}

	if ( ch != endc && endc != EOF )
		throw _T("RegEx syntax error\n(... no end to character list \")\"");

	return tmp.m_Left;
}
CRegExNode *CRegEx::CompleInline(CRegExNode *rp, LPCTSTR str)
{
	InitChar(str);

	rp->m_Left = CompileSub(EOF);

	while ( rp->m_Left != NULL )
		rp = rp->m_Left;

	EndofChar();

	return rp;
}
BOOL CRegEx::Compile(LPCTSTR str)
{
	CRegExNode *np;

	if ( m_CompleFlag != (REG_FLAG_REGEX | REG_FLAG_ESCCHAR) )
		str = SimpleRegEx(str, m_CompleFlag);

	m_Arg = 1;
	m_ArgStack.RemoveAll();
	m_Count = 0;
	m_bTrack = FALSE;
	m_CapArg.RemoveAll();
	TrackInit();
	RemoveAllNode();
	InitChar(str);

	try {
		//   +<----->+
		// -(s)-[a]-(e)-
		m_NodeHead = AllocNode(RGE_GROUPSTART);
		m_NodeHead->m_EChar = 0;
		m_NodeHead->m_SChar = 0;
		m_ArgStack.AddHead(0);
		if ( (m_NodeHead->m_Left = CompileSub(EOF)) == NULL )
			throw _T("RegEx Empty search string");
		for ( np = m_NodeHead ; np->m_Left != NULL ; )
			np = np->m_Left;
		np->m_Left = AllocNode(RGE_GROUPEND);
		np->m_Left->m_EChar = 0;
		m_ArgStack.RemoveHead();
		m_NodeHead->m_Right = np->m_Left;
		np->m_Left->m_Right = m_NodeHead;

	} catch(LPCTSTR msg) {
		m_ErrMsg = msg;
		RemoveAllNode();
	}

	EndofChar();

	return (m_NodeHead != NULL ? TRUE : FALSE);
}
BOOL CRegEx::IsSimple()
{
	CRegExNode *np = m_NodeHead;

	if ( np == NULL || np->m_Type != RGE_GROUPSTART )
		return FALSE;

	for ( np = np->m_Left ; np != NULL && np->m_Type == RGE_RANGECHAR ; np = np->m_Left ) {
		if ( np->m_SChar != np->m_EChar || np->m_Right != NULL )
			return FALSE;
	}

	if ( np == NULL || np->m_Type != RGE_GROUPEND || np->m_Left != NULL )
		return FALSE;

	return TRUE;
}
LPCTSTR CRegEx::SimpleRegEx(LPCTSTR str, int flag)
{
	LPCTSTR p;
	static CString tmp;

	tmp.Empty();

	switch(flag & REG_FLAG_MODEMASK) {
	case REG_FLAG_SIMPLE:
		if ( (flag & REG_FLAG_NOCASE) != 0 )
			tmp += _T("(?i)");
		for ( p = str ; *p != _T('\0') ; ) {
			if ( *p == _T('\\') ) {
				if ( (flag & REG_FLAG_ESCCHAR) == 0 )
					tmp += *p;
				tmp += *(p++);
				if ( *p != _T('\0') && (flag & REG_FLAG_ESCCHAR) != 0 )
					tmp += *(p++);
			} else if ( *p == _T('%') && (flag & REG_FLAG_ESCPAR) != 0 ) {
				if ( p[1] == _T('%') )
					tmp += *(p++);
				else
					tmp += _T('\\');
				p++;
			} else if ( _tcschr(_T("^$.+*?[({|"), *p) != NULL ) {
				tmp += _T('\\');
				tmp += *(p++);
			} else if ( *p < _T(' ') ) {
				tmp += _T('\\');
				tmp += (TCHAR)(_T('0') + ((*p >> 6) & 7));
				tmp += (TCHAR)(_T('0') + ((*p >> 3) & 7));
				tmp += (TCHAR)(_T('0') + (*(p++) & 7));
			} else
				tmp += *(p++);
		}
		break;

	case REG_FLAG_WILDCARD:
		if ( (flag & REG_FLAG_NOCASE) != 0 )
			tmp += _T("(?i)");
		for ( p = str ; *p != _T('\0') ; ) {
			if ( *p == _T('\\') ) {
				if ( (flag & REG_FLAG_ESCCHAR) == 0 )
					tmp += *p;
				tmp += *(p++);
				if ( *p != _T('\0') && (flag & REG_FLAG_ESCCHAR) != 0 )
					tmp += *(p++);
			} else if ( *p == _T('%') && (flag & REG_FLAG_ESCPAR) != 0 ) {
				if ( p[1] == _T('%') )
					tmp += *(p++);
				else
					tmp += _T('\\');
				p++;
			} else if ( *p == _T('*') ) {
				tmp += _T(".");
				tmp += *(p++);
				tmp += _T("?");
			} else if ( *p == _T('?') ) {
				tmp += _T(".");
				p++;
			} else if ( _tcschr(_T("^$.+[({|"), *p) != NULL ) {
				tmp += _T('\\');
				tmp += *(p++);
			} else if ( *p < _T(' ') ) {
				tmp += _T('\\');
				tmp += (TCHAR)(_T('0') + ((*p >> 6) & 7));
				tmp += (TCHAR)(_T('0') + ((*p >> 3) & 7));
				tmp += (TCHAR)(_T('0') + (*(p++) & 7));
			} else
				tmp += *(p++);
		}
		break;

	default:	// REG_FLAG_REGEX:
		if ( (flag & REG_FLAG_NOCASE) != 0 )
			tmp += _T("(?i)");
		for ( p = str ; *p != _T('\0') ; ) {
			if ( *p == _T('\\') ) {
				if ( (flag & REG_FLAG_ESCCHAR) == 0 )
					tmp += *p;
				tmp += *(p++);
				if ( *p != _T('\0') && (flag & REG_FLAG_ESCCHAR) != 0 )
					tmp += *(p++);
			} else if ( *p == _T('%') && (flag & REG_FLAG_ESCPAR) != 0 ) {
				if ( p[1] == _T('%') )
					tmp += *(p++);
				else
					tmp += _T('\\');
				p++;
			} else if ( *p < _T(' ') ) {
				tmp += _T('\\');
				tmp += (TCHAR)(_T('0') + ((*p >> 6) & 7));
				tmp += (TCHAR)(_T('0') + ((*p >> 3) & 7));
				tmp += (TCHAR)(_T('0') + (*(p++) & 7));
			} else
				tmp += *(p++);
		}
		break;
	}

	return tmp;
}

void CRegEx::AddQue(int sw, CRegExNode *np, CRegExWork *wp, int Flag)
{
	CRegExQue *qp;

	if ( np == NULL )
		return;

	for ( qp = m_QueHead[sw] ;  qp != NULL ; qp = qp->m_Next ) {
		if ( qp->m_Node == np ) {
			// 同じワークの同じノードの場合追加しない（リピート処理で起こりえる）
			if ( qp->m_Work->m_Seq == wp->m_Seq )
				return;
			// 条件付きで別ワークの同じノードを削除
			else {
				int qc = (qp->m_Flag & REG_NQFLAG_LOOP) == 0 ? 0 : qp->m_Work->m_Loop;
				int wc = (Flag & REG_NQFLAG_LOOP) == 0 ? 0 : wp->m_Loop;

				if ( qc == wc ) {
					if ( qp->m_Work->m_Seq > wp->m_Seq )
						qp->m_Work = wp;
					return;
				}
			}
		}
	}

	if ( m_QueFree == NULL ) {
		qp = new CRegExQue[REG_TABMEM_SIZE];
		qp->m_List = m_QueTop;
		m_QueTop = qp;
		for ( int n = 0 ; n < REG_TABMEM_SIZE ; n++ ) {
			qp->m_Next = m_QueFree;
			m_QueFree = qp++;
		}
	}
	qp = m_QueFree;
	m_QueFree = qp->m_Next;

	qp->m_Node = np;
	qp->m_Work = wp;
	qp->m_Flag = Flag;

	qp->m_Next = m_QueHead[sw];
	m_QueHead[sw] = qp;
}
CRegExQue *CRegEx::HeadQue(int sw)
{
	CRegExQue *qp;

	if ( (qp = m_QueHead[sw]) != NULL ) {
		m_QueHead[sw] = qp->m_Next;

		qp->m_Next = m_QueFree;
		m_QueFree = qp;
	}

	return qp;
}

BOOL CRegEx::MatchStr(LPCTSTR str, CRegExRes *res)
{
	int n, len;
	CStringD tmp;

	tmp = TstrToUni(str);
	tmp.Insert(0, REGSPCHAR_LINETOP);
	tmp += REGSPCHAR_LINEEND;

	len = tmp.GetLength();

	MatchCharInit();

	for ( n = 0 ; n < len ; n++ ) {
		if ( MatchChar(tmp[n], n, res) && (res->m_Status == REG_MATCH || res->m_Status == REG_MATCHOVER) )
			return TRUE;
	}

	return FALSE;
}
void CRegEx::ConvertRes(LPCWSTR pat, CStringW &buf, CRegExRes *res)
{
	int n;

	buf.Empty();
	while ( *pat != L'\0' ) {
		if ( pat[0] == L'%' && pat[1] == L'%' ) {
			buf += *(pat++);
			buf += *(pat++);
		} else if ( pat[0] == L'%' && (pat[1] >= L'0' && pat[1] <= L'9') ) {
			pat++;
			for ( n = 0 ; *pat >= L'0' && *pat <= L'9' ; pat++ )
					n = n * 10 + (*pat - L'0');
			if ( n < res->GetSize() )
				buf += res->GetAt(n).m_Str;
		} else
			buf += *(pat++);
	}
}
BOOL CRegEx::ConvertStr(LPCTSTR str, LPCTSTR pat, CString &buf)
{
	int n, a, len;
	CStringD tmp, wrk;
	CStringW wstr;
	CRegExRes res;
	BOOL rt = FALSE;

	tmp = TstrToUni(str);
	tmp.Insert(0, REGSPCHAR_LINETOP);
	tmp += REGSPCHAR_LINEEND;

	len = tmp.GetLength();

	MatchCharInit();

	for ( n = a = 0 ; n < len ; n++ ) {
		if ( !MatchChar(tmp[n], n, &res) )
			continue;
		do {
			if ( res.m_Status != REG_MATCH && res.m_Status != REG_MATCHOVER )
				break;
			// A match has to go on behind the last one
			if ( (int)res.m_Idx[res[0].m_SPos] < a )
				continue;
			while ( a < (int)res.m_Idx[res[0].m_SPos] )
				wrk += tmp[a++];
			ConvertRes(TstrToUni(pat), wstr, &res);
			wrk += wstr;
			if ( res[0].m_EPos < res.m_Idx.GetSize() )
				a = res.m_Idx[res[0].m_EPos];
			else
				a = n + 1;
			rt = TRUE;
		} while ( MatchNext(&res) );
	}

	while ( a < len )
		wrk += tmp[a++];

	buf = wrk;
	return rt;
}
int CRegEx::SplitStr(LPCTSTR str, CStringArray &data)
{
	int n, a, len;
	CStringD tmp;
	CRegExRes res;

	tmp = TstrToUni(str);
	tmp.Insert(0, REGSPCHAR_LINETOP);
	tmp += REGSPCHAR_LINEEND;

	len = tmp.GetLength();

	MatchCharInit();
	data.RemoveAll();

	for ( n = a = 0 ; n < len && m_bTrack ; n++ ) {
		if ( !MatchChar(tmp[n], n, &res) )
			continue;
		do {
			if ( res.m_Status != REG_MATCH && res.m_Status != REG_MATCHOVER )
				break;
			data.Add(UniToTstr(tmp.Mid(a, res.m_Idx[res[0].m_SPos] - a)));
			if ( res[0].m_EPos < res.m_Idx.GetSize() )
				a = res.m_Idx[res[0].m_EPos];
			else
				a = n + 1;
		} while ( MatchNext(&res) );
	}

	for ( ; n < len ; ) {
		// A match has to go on behind the last one
		if ( MatchChar(tmp[n], n, &res) && (res.m_Status == REG_MATCH || res.m_Status == REG_MATCHOVER) &&
				(int)res.m_Idx[res[0].m_SPos] >= a && (res[0].m_EPos >= res.m_Idx.GetSize() || (int)res.m_Idx[res[0].m_EPos] > a) ) {
			data.Add(UniToTstr(tmp.Mid(a, res.m_Idx[res[0].m_SPos] - a)));
			if ( res[0].m_EPos < res.m_Idx.GetSize() )
				n = a = res.m_Idx[res[0].m_EPos];
			else
				n = a = n + 1;
		} else
			n++;
	}

	if ( a < (len - 1) )
		data.Add(UniToTstr(tmp.Mid(a, len - 1 - a)));

	return (int)data.GetSize();
}

void CRegEx::MatchCharInit()
{
	CRegExWork *wp;

	while ( HeadQue(0) != NULL );
	while ( HeadQue(1) != NULL );
	while ( HeadQue(2) != NULL );

	TrackInit();

	m_WorkSeq = 0;
	while ( (wp = m_WorkHead) != NULL ) {
		m_WorkHead = wp->m_Next;
		wp->m_Next = m_WorkFree;
		m_WorkFree = wp;
	}
}
DCHAR CRegEx::RevLowerUpeer(DCHAR ch)
{
	if ( IsWchar(ch) && iswascii((WCHAR)ch) ) {
		if ( iswlower((WCHAR)ch) )
			return (DCHAR)towupper((WCHAR)ch);
		else if ( iswupper((WCHAR)ch) )
			return (DCHAR)towlower((WCHAR)ch);
	}
	return 0;
}
BOOL CRegEx::MatchChar(DCHAR ch, int idx, CRegExRes *res)
{
	int i, Pos, Que;
	int min, max;
	CRegExNode *np, *ip;
	CRegExQue *qp, *qtp;
	CRegExWork *wp, *wtp;
	CRegExWork *whp = NULL;
	CRegExWork *wop = NULL;
	int Flag;
	DCHAR sch;

	if ( m_NodeHead == NULL ) {
		if ( res != NULL ) {
			res->Clear();
			res->m_Status = REG_MATCH;
		}
		return TRUE;
	} else if ( ch == 0 || (ch >= 0x180B && ch <= 0x180D) || (ch >= 0xFE00 && ch <= 0xFE0F) || (ch >= 0xE0100 && ch <= 0xE01EF) )
		return FALSE;

	if ( m_bTrack ) {
		// Keep some characters before the current attempt for (?<=...)
		if ( m_TrackTop > (REG_MAXREP * 2) ) {
			i = m_TrackTop - REG_MAXREP;
			m_TrackStr.Delete(0, i);
			m_TrackIdx.RemoveAt(0, i);
			m_TrackTop -= i;
			if ( m_TrackLast >= 0 )
				m_TrackLast -= i;
		}
		m_TrackStr += ch;
		m_TrackIdx.Add(idx);
		m_bTrackRest = TRUE;
		return MatchNext(res);
	}

	if ( m_WorkFree == NULL ) {
		wp = new CRegExWork[REG_TABMEM_SIZE];
		wp->m_List = m_WorkTop;
		m_WorkTop = wp;
		for ( i = 0 ; i < REG_TABMEM_SIZE ; i++ ) {
			wp->m_Next = m_WorkFree;
			m_WorkFree = wp++;
		}
	}

	wp = m_WorkFree;
	m_WorkFree = wp->m_Next;

	wp->m_Next = m_WorkHead;
	m_WorkHead = wp;

	wp->m_Work.SetSize(m_Arg);
	wp->m_Done.SetSize(m_Arg);
	wp->m_Counter.SetSize(m_Count);
	wp->m_LoopPos.SetSize(m_Count);
	wp->m_LoopSame.SetSize(m_Count);
	for ( i = 0 ; i < m_Count ; i++ )
		wp->m_LoopPos[i] = wp->m_LoopSame[i] = 0;
	wp->m_DupDone = FALSE;
	wp->m_Pos = 0;
	wp->m_Str.Empty();
	wp->m_Seq = m_WorkSeq++;
	wp->m_Idx.RemoveAll();
	AddQue(0, m_NodeHead, wp, 0);

	m_WorkCount = 0;
	for ( wp = m_WorkHead ; wp != NULL ; wp = wp->m_Next ) {
		wp->m_Die = TRUE;
		wp->m_Pos = wp->m_Str.GetLength();
		wp->m_Str += ch;
		wp->m_Idx.Add(idx);
		m_WorkCount++;
	}

	//TRACE("%d\n", m_WorkCount);

	for ( Que = 0 ; Que < 2 ; Que++ ) {
		while ( (qp = HeadQue(Que)) != NULL ) {
			np = qp->m_Node;
			wp = qp->m_Work;
			Flag = qp->m_Flag;

			//TRACE("%d(%d:%d) ", wp->m_Seq, np->m_Type, Que);

			switch(np->m_Type) {
			case RGE_GROUPSTART:
				i = np->m_EChar;

				Pos = wp->m_Pos + Que;
				if ( wp->m_Work[i].m_SPos >= wp->m_Work[i].m_EPos || wp->m_Work[i].m_EPos != Pos )
					wp->m_Work[i].m_SPos = wp->m_Work[i].m_EPos = Pos;

				wp->m_Work[i].m_FrArg.RemoveAll();
				wp->m_Work[i].m_BkArg.RemoveAll();
				wp->m_Work[i].m_Done = FALSE;
				wp->m_Work[i].m_Flag = Flag;

				AddQue(Que, np->m_Left, wp, Flag);
				break;
			case RGE_GROUPEND:
				i = np->m_Right->m_EChar;
				wp->m_Work[i].m_EPos = wp->m_Pos + Que;
				wp->m_Work[i].m_Done = TRUE;
				wp->m_Work[i].m_Del = (np->m_EChar == REG_BLOCK_STD ? FALSE : TRUE);
				Flag = wp->m_Work[i].m_Flag;

				while ( !wp->m_Work[i].m_FrArg.IsEmpty() ) {
					Pos = wp->m_Work[i].m_FrArg.RemoveHead();
					if ( wp->m_Work[i].m_SPos == wp->m_Work[Pos].m_SPos )
						wp->m_Work[i].m_SPos = wp->m_Work[Pos].m_SPos = wp->m_Work[Pos].m_EPos;
				}
				while ( !wp->m_Work[i].m_BkArg.IsEmpty() ) {
					Pos = wp->m_Work[i].m_BkArg.RemoveHead();
					if ( wp->m_Work[i].m_EPos == wp->m_Work[Pos].m_EPos )
						wp->m_Work[i].m_EPos = wp->m_Work[Pos].m_EPos = wp->m_Work[Pos].m_SPos;
				}

				wp->m_Work[i].m_Str = wp->m_Str.Mid(wp->m_Work[i].m_SPos, wp->m_Work[i].m_EPos - wp->m_Work[i].m_SPos);

				switch(np->m_EChar) {
				case REG_BLOCK_RIGHT:		// ...(?=...) or ...(?!...)
					wp->m_Work[np->m_SChar].m_BkArg.AddHead(i);
					break;
				case REG_BLOCK_LEFT:		// (?<=...)... or (?<!...)...
					wp->m_Work[np->m_SChar].m_FrArg.AddTail(i);
					break;
				}

				if ( i == 0 ) {
					// An empty match is not reported and must not replace a found one
					if ( wp->m_Work[i].m_SPos < wp->m_Work[i].m_EPos ) {
						wp->m_Done = wp->m_Work;
						// 先のワークを優先して後ワークを削除
						if ( whp == NULL )
							whp = wp;
						else if ( whp->m_Seq > wp->m_Seq ) {
							whp->m_DupDone = TRUE;
							whp = wp;
						} else if ( whp->m_Seq < wp->m_Seq )
							wp->m_DupDone = TRUE;
					}
				}

				AddQue(Que, np->m_Left, wp, Flag);
				break;

			case RGE_LOOPSTART:
				wp->m_Counter[np->m_SChar] = 0;
				AddQue(Que, np->m_Left, wp, Flag);
				if ( np->m_EChar == 0 )
					AddQue(Que, np->m_Right, wp, Flag);
				break;
			case RGE_LOOPEND:
				i = ++(wp->m_Counter[np->m_SChar]);
				min = np->m_EChar >> 16;
				max = np->m_EChar & 0xFFFF;
				Flag &= ~REG_NQFLAG_LOOP;
				// Repeating an empty match again and again would not end
				Pos = wp->m_Pos + Que;
				if ( (int)wp->m_LoopPos[np->m_SChar] != Pos ) {
					wp->m_LoopPos[np->m_SChar] = Pos;
					wp->m_LoopSame[np->m_SChar] = 0;
				}
				if ( i >= min )
					AddQue(Que, np->m_Left, wp, Flag);
				if ( i < min || (i < max && wp->m_LoopSame[np->m_SChar] < REG_LOOP_MAXSAME) ) {
					wp->m_LoopSame[np->m_SChar]++;
					wp->m_Loop = i;
					AddQue(Que, np->m_Right, wp, Flag | (max < REG_MAXREP ? REG_NQFLAG_LOOP : 0));
				}
				break;
			case RGE_LOOPSHORT:
				i = np->m_EChar;
				if ( wp->m_Work[i].m_Done )
					break;
				if ( Que > 0 )
					AddQue(2, np, wp, Flag);
				else
					AddQue(Que, np->m_Left, wp, Flag);
				break;

			case RGE_GREEDSTART:
				Flag |= REG_NQFLAG_GREED;
				AddQue(Que, np->m_Left, wp, Flag);
				break;
			case RGE_GREEDEND:
				Flag &= ~REG_NQFLAG_GREED;
				AddQue(Que, np->m_Left, wp, Flag);
				break;

			case RGE_BRANCHES:
				AddQue(Que, np->m_Left,  wp, Flag);
				AddQue(Que, np->m_Right, wp, Flag);
				break;

			case RGE_LINETOP:
				if ( Que > 0 )
					AddQue(2, np, wp, Flag);
				else if ( ch == L'\n' || ch == REGSPCHAR_LINETOP )
					AddQue(1, np->m_Left, wp, Flag);
				break;
			case RGE_NEGTOP:
				if ( Que > 0 )
					AddQue(2, np, wp, Flag);
				else if ( ch != L'\n' && ch != REGSPCHAR_LINETOP )
					AddQue(1, np->m_Left, wp, Flag);
				break;

			case RGE_LINEBTM:
				if ( Que > 0 )
					AddQue(2, np, wp, Flag);
				else if ( ch == L'\r' || ch == REGSPCHAR_LINEEND )
					AddQue(1, np->m_Left, wp, Flag);
				break;
			case RGE_NEGBTM:
				if ( Que > 0 )
					AddQue(2, np, wp, Flag);
				else if ( ch != L'\r' && ch != REGSPCHAR_LINEEND )
					AddQue(1, np->m_Left, wp, Flag);
				break;

			case RGE_CHKMAP:
				if ( Que > 0 )
					AddQue(2, np, wp, Flag);
				else if ( ch >= np->m_SChar && ch <= np->m_EChar && (np->m_Map[(ch - np->m_SChar) / REG_MAPBITS] & (1 << ((ch - np->m_SChar) % REG_MAPBITS))) != 0 )
					AddQue(1, np->m_Left, wp, Flag);
				else if ( (Flag & REG_NQFLAG_NOCASE) != 0 && (sch = RevLowerUpeer(ch)) != 0 ) {
					if ( sch >= np->m_SChar && sch <= np->m_EChar && (np->m_Map[(sch - np->m_SChar) / REG_MAPBITS] & (1 << ((sch - np->m_SChar) % REG_MAPBITS))) != 0 )
						AddQue(1, np->m_Left, wp, Flag);
				}
				break;
			case RGE_NEGMAP:
				if ( Que > 0 )
					AddQue(2, np, wp, Flag);
				else if ( IsRegSpChar(ch) )		// top or end of the string, not a character
					break;
				else if ( ch < np->m_SChar || ch > np->m_EChar || (np->m_Map[(ch - np->m_SChar) / REG_MAPBITS] & (1 << ((ch - np->m_SChar) % REG_MAPBITS))) == 0 ) {
					// Both cases have to be outside of the class
					if ( (Flag & REG_NQFLAG_NOCASE) == 0 || (sch = RevLowerUpeer(ch)) == 0 ||
							sch < np->m_SChar || sch > np->m_EChar || (np->m_Map[(sch - np->m_SChar) / REG_MAPBITS] & (1 << ((sch - np->m_SChar) % REG_MAPBITS))) == 0 )
						AddQue(1, np->m_Left, wp, Flag);
				}
				break;

			case RGE_RANGECHAR:
				if ( Que > 0 )
					AddQue(2, np, wp, Flag);
				else {
					for ( ip = np ; ip != NULL ; ip = ip->m_Right ) {
						if ( ch >= ip->m_SChar && ch <= ip->m_EChar )
							break;
					}
					if ( ip != NULL )
						AddQue(1, np->m_Left, wp, Flag);
					else if ( (Flag & REG_NQFLAG_NOCASE) != 0 && (sch = RevLowerUpeer(ch)) != 0 ) {
						for ( ip = np ; ip != NULL ; ip = ip->m_Right ) {
							if ( sch >= ip->m_SChar && sch <= ip->m_EChar )
								break;
						}
						if ( ip != NULL )
							AddQue(1, np->m_Left, wp, Flag);
					}
				}
				break;
			case RGE_NEGCHAR:
				if ( Que > 0 )
					AddQue(2, np, wp, Flag);
				else if ( IsRegSpChar(ch) )
					break;
				else {
					for ( ip = np ; ip != NULL ; ip = ip->m_Right ) {
						if ( ch >= ip->m_SChar && ch <= ip->m_EChar )
							break;
					}
					if ( ip == NULL && (Flag & REG_NQFLAG_NOCASE) != 0 && (sch = RevLowerUpeer(ch)) != 0 ) {
						for ( ip = np ; ip != NULL ; ip = ip->m_Right ) {
							if ( sch >= ip->m_SChar && sch <= ip->m_EChar )
								break;
						}
					}
					if ( ip == NULL )
						AddQue(1, np->m_Left, wp, Flag);
				}
				break;

			case RGE_NOCASE:
				Flag |= REG_NQFLAG_NOCASE;
				AddQue(Que, np->m_Left, wp, Flag);
				break;
			case RGE_CASE:
				Flag &= ~REG_NQFLAG_NOCASE;
				AddQue(Que, np->m_Left, wp, Flag);
				break;
			}
		}

		//TRACE("\n");
	}

	// ノードキューのワークをチェックして再構築
	qtp = NULL;
	while ( (qp = m_QueHead[2]) != NULL ) {
		m_QueHead[2] = qp->m_Next;
		// ワークの文字数と重なった終了を基準に削除
		if (qp->m_Work == NULL || qp->m_Work->m_Pos > REG_MAXREP || qp->m_Work->m_DupDone ) {
			qp->m_Next = m_QueFree;
			m_QueFree = qp;
		} else {
			if ( qp->m_Work == whp && (qp->m_Flag & REG_NQFLAG_GREED) != 0 )
				whp = NULL;
			if ( qp->m_Work != NULL )
				qp->m_Work->m_Die = FALSE;
			qp->m_Next = qtp;
			qtp = qp;
		}
	}
	m_QueHead[0] = qtp;

	// ワークキューを再構築
	wtp = NULL;
	while ( (wp = m_WorkHead) != NULL ) {
		m_WorkHead = wp->m_Next;
		if ( wp->m_Die ) {
			wp->m_Next = m_WorkFree;
			m_WorkFree = wp;
			if ( wp->m_Done[0].m_SPos < wp->m_Done[0].m_EPos && (wop == NULL || wop->m_Seq > wp->m_Seq) )
				wop = wp;
		} else {
			wp->m_Next = wtp;
			wtp = wp;
		}
	}
	if ( (m_WorkHead = wtp) == NULL )
		m_WorkSeq = 0;

	if ( res != NULL ) {
		if ( whp != NULL ) {
			*res = whp->m_Done;
			res->m_Idx = whp->m_Idx;
			res->m_Str = whp->m_Str;
			res->m_Status = (whp->m_Die ? REG_MATCH : REG_MATCHMORE);
		} else if ( wop != NULL ) {
			*res = wop->m_Done;
			res->m_Idx = wop->m_Idx;
			res->m_Str = wop->m_Str;
			res->m_Status = REG_MATCHOVER;
		} else
			res->m_Status = (m_WorkHead != NULL ? REG_CONTINUE : REG_NOMATCH);
	}

	return (whp != NULL || wop != NULL ? TRUE : FALSE);
}

//////////////////////////////////////////////////////////////////////
// Backtracking matcher
//
// MatchChar() follows all alternatives at once with one set of group
// positions, which is not enough for (?!...), (?<!...), \1 and for a
// lookahead in the middle of a pattern. Such a pattern is run here on the
// characters received so far. An attempt which reached the end of them is
// repeated with the next character.

#define	REG_TRACK_FAIL		0
#define	REG_TRACK_MATCH		1
#define	REG_TRACK_ABORT		2		// undecided or too many steps

// m_TrackVal : 4 values for each group, 2 for each loop
#define	REG_TRACK_SPOS(i)	((i) * 4)
#define	REG_TRACK_EPOS(i)	((i) * 4 + 1)
#define	REG_TRACK_OPEN(i)	((i) * 4 + 2)
#define	REG_TRACK_FLAG(i)	((i) * 4 + 3)
#define	REG_TRACK_COUNT(i)	(m_Arg * 4 + (i) * 2)
#define	REG_TRACK_LOOP(i)	(m_Arg * 4 + (i) * 2 + 1)

void CRegEx::TrackInit()
{
	m_TrackStr.Empty();
	m_TrackIdx.RemoveAll();
	m_TrackTop = 0;
	m_TrackLast = (-1);
	m_bTrackRest = FALSE;
	m_TrackBackLen = 0;
	m_TrackUndoLen = 0;
}
void CRegEx::TrackSet(int idx, int value)
{
	if ( m_TrackUndoLen >= (int)m_TrackUndo.GetSize() )
		m_TrackUndo.SetSize(m_TrackUndoLen + 1024);

	m_TrackUndo[m_TrackUndoLen].m_Idx = idx;
	m_TrackUndo[m_TrackUndoLen].m_Value = m_TrackVal[idx];
	m_TrackUndoLen++;

	m_TrackVal[idx] = value;
}
void CRegEx::TrackPush(CRegExNode *np, int pos, int Flag)
{
	if ( m_TrackBackLen >= (int)m_TrackBack.GetSize() )
		m_TrackBack.SetSize(m_TrackBackLen + 1024);

	m_TrackBack[m_TrackBackLen].m_Node = np;
	m_TrackBack[m_TrackBackLen].m_Pos = pos;
	m_TrackBack[m_TrackBackLen].m_Flag = Flag;
	m_TrackBack[m_TrackBackLen].m_UndoLen = m_TrackUndoLen;
	m_TrackBackLen++;
}
void CRegEx::TrackUndoTo(int len)
{
	while ( m_TrackUndoLen > len ) {
		m_TrackUndoLen--;
		m_TrackVal[m_TrackUndo[m_TrackUndoLen].m_Idx] = m_TrackUndo[m_TrackUndoLen].m_Value;
	}
}
BOOL CRegEx::TrackCheckChar(CRegExNode *np, DCHAR ch, int Flag)
{
	int n;
	BOOL hit = FALSE;
	BOOL neg = (np->m_Type == RGE_NEGCHAR || np->m_Type == RGE_NEGMAP ? TRUE : FALSE);
	CRegExNode *ip;

	if ( IsRegSpChar(ch) )
		return FALSE;

	for ( n = 0 ; n < 2 && !hit ; n++ ) {
		if ( n > 0 && ((Flag & REG_NQFLAG_NOCASE) == 0 || (ch = RevLowerUpeer(ch)) == 0) )
			break;

		if ( np->m_Type == RGE_CHKMAP || np->m_Type == RGE_NEGMAP ) {
			if ( ch >= np->m_SChar && ch <= np->m_EChar && (np->m_Map[(ch - np->m_SChar) / REG_MAPBITS] & (1 << ((ch - np->m_SChar) % REG_MAPBITS))) != 0 )
				hit = TRUE;
		} else {
			for ( ip = np ; ip != NULL && !hit ; ip = ip->m_Right ) {
				if ( ch >= ip->m_SChar && ch <= ip->m_EChar )
					hit = TRUE;
			}
		}
	}

	return (hit != neg ? TRUE : FALSE);
}
int CRegEx::TrackFixLen(CRegExNode *np, CRegExNode *ep)
{
	int len = 0;

	// Number of characters between np and ep, -1 if it is not fixed
	for ( ; np != NULL && np != ep ; np = np->m_Left ) {
		switch(np->m_Type) {
		case RGE_CHKMAP: case RGE_NEGMAP:
		case RGE_RANGECHAR: case RGE_NEGCHAR:
			len++;
			break;
		case RGE_NOCASE: case RGE_CASE:
		case RGE_LINETOP: case RGE_NEGTOP:
		case RGE_LINEBTM: case RGE_NEGBTM:
			break;
		default:
			return (-1);
		}
	}
	return len;
}
int CRegEx::TrackRun(CRegExNode *top, CRegExNode *ep, int &pos, int target, int reject, int Flag)
{
	int i, n, rc, min, max, len, limit;
	int BackBase = m_TrackBackLen;
	int UndoBase = m_TrackUndoLen;
	BOOL hit, fail, save;
	DCHAR ch;
	CRegExNode *np = top;

	// Runs from top to ep. The end has to be target (if >= 0) and must not be reject.
	for ( ; ; ) {
		if ( ++m_TrackStep > REG_TRACK_MAXSTEP )
			return REG_TRACK_ABORT;

		fail = FALSE;

		if ( np == ep ) {
			if ( (target < 0 || pos == target) && pos != reject ) {
				m_TrackBackLen = BackBase;
				return REG_TRACK_MATCH;
			}
			fail = TRUE;

		} else if ( np == NULL ) {
			fail = TRUE;

		} else switch(np->m_Type) {
		case RGE_GROUPSTART:
			i = np->m_EChar;
			TrackSet(REG_TRACK_OPEN(i), pos);
			TrackSet(REG_TRACK_FLAG(i), Flag);

			if ( np->m_Left->m_Type == RGE_GREEDSTART ) {		// (?>...)
				if ( (rc = TrackRun(np->m_Left, np->m_Right, pos, (-1), (-1), Flag)) == REG_TRACK_ABORT )
					return rc;
				else if ( rc == REG_TRACK_FAIL )
					fail = TRUE;
				else
					np = np->m_Right;
				break;
			}

			// "^" and "$" are compiled as a group too
			if ( (np->m_Left->m_Type == RGE_LINETOP || np->m_Left->m_Type == RGE_LINEBTM) && np->m_Left->m_Left == np->m_Right ) {
				np = np->m_Left;
				break;
			}

			switch(np->m_Right->m_EChar) {
			case REG_BLOCK_RIGHT:			// (?=...)
			case REG_BLOCK_NEGRIGHT:		// (?!...)
				save = m_bTrackHitEnd;
				limit = m_TrackLimit;
				m_bTrackHitEnd = FALSE;
				m_TrackLimit = m_TrackStr.GetLength();
				n = pos;
				rc = TrackRun(np->m_Left, np->m_Right, n, (-1), (-1), Flag);
				hit = m_bTrackHitEnd;
				m_TrackLimit = limit;
				if ( rc == REG_TRACK_ABORT ) {
					m_bTrackHitEnd |= save;
					return rc;
				}
				if ( np->m_Right->m_EChar == REG_BLOCK_NEGRIGHT ) {
					// Not decided before the following characters are known
					if ( rc == REG_TRACK_FAIL && hit )
						return REG_TRACK_ABORT;
					m_bTrackHitEnd = save;
					fail = (rc == REG_TRACK_MATCH ? TRUE : FALSE);
				} else {
					m_bTrackHitEnd = (rc == REG_TRACK_FAIL && hit ? TRUE : save);
					fail = (rc == REG_TRACK_FAIL ? TRUE : FALSE);
				}
				np = np->m_Right->m_Left;
				break;

			case REG_BLOCK_LEFT:			// (?<=...)
			case REG_BLOCK_NEGLEFT:			// (?<!...)
				limit = m_TrackLimit;
				m_TrackLimit = pos;
				rc = REG_TRACK_FAIL;
				if ( (len = TrackFixLen(np->m_Left, np->m_Right)) >= 0 )
					min = max = len;
				else {
					min = 0;
					max = REG_MAXREP;
				}
				for ( i = min ; i <= max && i <= pos && rc == REG_TRACK_FAIL ; i++ ) {
					n = pos - i;
					rc = TrackRun(np->m_Left, np->m_Right, n, pos, (-1), Flag);
				}
				m_TrackLimit = limit;
				if ( rc == REG_TRACK_ABORT )
					return rc;
				fail = ((rc == REG_TRACK_MATCH) == (np->m_Right->m_EChar == REG_BLOCK_NEGLEFT) ? TRUE : FALSE);
				np = np->m_Right->m_Left;
				break;

			default:
				np = np->m_Left;
				break;
			}
			break;

		case RGE_GROUPEND:
			i = np->m_Right->m_EChar;
			if ( np->m_EChar == REG_BLOCK_STD ) {
				TrackSet(REG_TRACK_SPOS(i), m_TrackVal[REG_TRACK_OPEN(i)]);
				TrackSet(REG_TRACK_EPOS(i), pos);
			}
			Flag = m_TrackVal[REG_TRACK_FLAG(i)];
			np = np->m_Left;
			break;

		case RGE_LOOPSTART:
			if ( np->m_Left->m_Type == RGE_GREEDSTART && (np != top || ep != np->m_Right) ) {	// possessive, no way back into the loop
				if ( (rc = TrackRun(np, np->m_Right, pos, (-1), (-1), Flag)) == REG_TRACK_ABORT )
					return rc;
				else if ( rc == REG_TRACK_FAIL )
					fail = TRUE;
				else
					np = np->m_Right;
				break;
			}

			TrackSet(REG_TRACK_COUNT(np->m_SChar), 0);
			TrackSet(REG_TRACK_LOOP(np->m_SChar), pos);

			if ( np->m_EChar == 0 ) {
				if ( np->m_Left->m_Type == RGE_LOOPSHORT ) {
					TrackPush(np->m_Left, pos, Flag);
					np = np->m_Right;
				} else {
					TrackPush(np->m_Right, pos, Flag);
					np = np->m_Left;
				}
			} else
				np = np->m_Left;
			break;

		case RGE_LOOPEND:
			i = m_TrackVal[REG_TRACK_COUNT(np->m_SChar)] + 1;
			n = m_TrackVal[REG_TRACK_LOOP(np->m_SChar)];
			min = np->m_EChar >> 16;
			max = np->m_EChar & 0xFFFF;

			TrackSet(REG_TRACK_COUNT(np->m_SChar), i);
			TrackSet(REG_TRACK_LOOP(np->m_SChar), pos);

			if ( i < min )
				np = np->m_Right;
			else if ( i >= max || n == pos )		// an empty repetition would never end
				np = np->m_Left;
			else if ( np->m_Right->m_Type == RGE_LOOPSHORT ) {
				TrackPush(np->m_Right, pos, Flag);
				np = np->m_Left;
			} else {
				TrackPush(np->m_Left, pos, Flag);
				np = np->m_Right;
			}
			break;

		case RGE_BRANCHES:
			if ( np->m_Right != NULL ) {
				TrackPush(np->m_Left, pos, Flag);
				np = np->m_Right;
			} else
				np = np->m_Left;
			break;

		case RGE_LINETOP:
		case RGE_NEGTOP:
			ch = (pos > 0 ? m_TrackStr[pos - 1] : 0);
			hit = (ch == L'\n' || ch == REGSPCHAR_LINETOP ? TRUE : FALSE);
			if ( hit != (np->m_Type == RGE_LINETOP ? TRUE : FALSE) )
				fail = TRUE;
			np = np->m_Left;
			break;

		case RGE_LINEBTM:
		case RGE_NEGBTM:
			if ( pos >= m_TrackStr.GetLength() ) {
				m_bTrackHitEnd = TRUE;
				fail = TRUE;
				break;
			}
			ch = m_TrackStr[pos];
			hit = (ch == L'\r' || ch == REGSPCHAR_LINEEND ? TRUE : FALSE);
			if ( hit != (np->m_Type == RGE_LINEBTM ? TRUE : FALSE) )
				fail = TRUE;
			np = np->m_Left;
			break;

		case RGE_CHKMAP:
		case RGE_NEGMAP:
		case RGE_RANGECHAR:
		case RGE_NEGCHAR:
			if ( pos >= m_TrackLimit ) {
				if ( pos >= m_TrackStr.GetLength() )
					m_bTrackHitEnd = TRUE;
				fail = TRUE;
			} else if ( TrackCheckChar(np, m_TrackStr[pos], Flag) ) {
				pos++;
				np = np->m_Left;
			} else
				fail = TRUE;
			break;

		case RGE_BACKREF:
			i = np->m_SChar;
			n = m_TrackVal[REG_TRACK_SPOS(i)];
			len = m_TrackVal[REG_TRACK_EPOS(i)];
			if ( n < 0 ) {				// the group did not take part
				fail = TRUE;
				break;
			}
			for ( ; n < len ; n++, pos++ ) {
				if ( pos >= m_TrackLimit ) {
					if ( pos >= m_TrackStr.GetLength() )
						m_bTrackHitEnd = TRUE;
					break;
				}
				ch = m_TrackStr[pos];
				if ( ch != m_TrackStr[n] && ((Flag & REG_NQFLAG_NOCASE) == 0 || RevLowerUpeer(ch) != m_TrackStr[n]) )
					break;
			}
			if ( n < len )
				fail = TRUE;
			np = np->m_Left;
			break;

		case RGE_NOCASE:
			Flag |= REG_NQFLAG_NOCASE;
			np = np->m_Left;
			break;
		case RGE_CASE:
			Flag &= ~REG_NQFLAG_NOCASE;
			np = np->m_Left;
			break;

		default:		// RGE_LOOPSHORT, RGE_GREEDSTART, RGE_GREEDEND
			np = np->m_Left;
			break;
		}

		if ( fail ) {
			if ( m_TrackBackLen <= BackBase ) {
				TrackUndoTo(UndoBase);
				return REG_TRACK_FAIL;
			}
			m_TrackBackLen--;
			np   = m_TrackBack[m_TrackBackLen].m_Node;
			pos  = m_TrackBack[m_TrackBackLen].m_Pos;
			Flag = m_TrackBack[m_TrackBackLen].m_Flag;
			TrackUndoTo(m_TrackBack[m_TrackBackLen].m_UndoLen);
		}
	}
}
BOOL CRegEx::MatchNext(CRegExRes *res)
{
	int i, n, rc, pos, len, base, status;
	CRegExArg arg;

	// Next match in the characters which are left after the last one
	if ( !m_bTrack || !m_bTrackRest )
		return FALSE;

	m_bTrackRest = FALSE;
	m_TrackStep = 0;
	status = REG_NOMATCH;
	len = m_TrackStr.GetLength();

	for ( ; m_TrackTop < len ; m_TrackTop++, m_TrackLast = (-1) ) {
		m_TrackVal.SetSize(m_Arg * 4 + m_Count * 2);
		for ( i = 0 ; i < (int)m_TrackVal.GetSize() ; i++ )
			m_TrackVal[i] = (-1);

		m_TrackBackLen = m_TrackUndoLen = 0;
		m_TrackLimit = len;
		m_bTrackHitEnd = FALSE;

		pos = m_TrackTop;
		rc = TrackRun(m_NodeHead->m_Left, m_NodeHead->m_Right, pos, (-1), m_TrackTop, 0);

		if ( m_TrackStep > REG_TRACK_MAXSTEP ) {	// give up the characters up to here
			m_TrackTop = len;
			break;
		}

		if ( m_bTrackHitEnd && (len - m_TrackTop) <= REG_MAXREP ) {
			if ( rc != REG_TRACK_MATCH || pos == m_TrackLast ) {
				status = REG_CONTINUE;
				break;
			}
			m_TrackLast = pos;
			status = REG_MATCHMORE;
		} else if ( rc == REG_TRACK_MATCH )
			status = (pos < len ? REG_MATCHOVER : REG_MATCH);
		else
			continue;

		if ( res != NULL ) {
			m_TrackVal[REG_TRACK_SPOS(0)] = m_TrackTop;
			m_TrackVal[REG_TRACK_EPOS(0)] = pos;

			base = m_TrackTop;
			for ( i = 1 ; i < m_Arg ; i++ ) {
				n = m_TrackVal[REG_TRACK_SPOS(i)];
				if ( n >= 0 && n < base )
					base = n;
			}

			res->m_Data.RemoveAll();
			for ( i = 0 ; i < m_Arg ; i++ ) {
				if ( (n = m_TrackVal[REG_TRACK_SPOS(i)]) < 0 )
					continue;
				arg.m_SPos = n - base;
				arg.m_EPos = m_TrackVal[REG_TRACK_EPOS(i)] - base;
				arg.m_Str  = m_TrackStr.Mid(n, arg.m_EPos - arg.m_SPos);
				arg.m_Del  = FALSE;
				res->m_Data.Add(arg);
			}

			res->m_Str = m_TrackStr.Mid(base);
			res->m_Idx.RemoveAll();
			for ( i = base ; i < len ; i++ )
				res->m_Idx.Add(m_TrackIdx[i]);
		}

		if ( status != REG_MATCHMORE ) {
			m_TrackTop = pos;
			m_TrackLast = (-1);
			m_bTrackRest = (pos < len ? TRUE : FALSE);
		}
		break;
	}

	if ( res != NULL )
		res->m_Status = status;

	return (status == REG_NOMATCH || status == REG_CONTINUE ? FALSE : TRUE);
}
