#include "stdafx.h"
#include "TxtBreaker.h"

namespace {
	inline BOOL IsHighSurrogate( TCHAR ch ) {
		return ( ch >= 0xD800 ) && ( ch <= 0xDBFF );
	}
	inline BOOL IsLowSurrogate( TCHAR ch ) {
		return ( ch >= 0xDC00 ) && ( ch <= 0xDFFF );
	}
}

// The half-width and the ideographic space are the break opportunities of
// the SPACE kind; the zero-width space joins them - a break point that
// costs no width, so a long URL with preplanted U+200Bs wraps at them
// instead of at any character. The no-break space stays inside the WORD
// run around it.
BOOL TxtBreaker::_IsSpaceChar( unsigned int uCodePoint ) {
	return ( uCodePoint == 0x0020 ) || ( uCodePoint == 0x3000 ) || ( uCodePoint == 0x200B );
}

// Han (unified, extension A, compatibility) breaks between its
// characters; kana joins that per-character breaking, the usual CJK IM
// behavior.
BOOL TxtBreaker::_IsCjkChar( unsigned int uCodePoint ) {
	return ( ( uCodePoint >= 0x4E00 ) && ( uCodePoint <= 0x9FFF ) )
		|| ( ( uCodePoint >= 0x3400 ) && ( uCodePoint <= 0x4DBF ) )
		|| ( ( uCodePoint >= 0xF900 ) && ( uCodePoint <= 0xFAFF ) )
		|| ( ( uCodePoint >= 0x3040 ) && ( uCodePoint <= 0x30FF ) );
}

// kinsoku, the line-start rule: closing punctuation must not open a line.
// CJK and full-width forms of the usual suspects (comma, full stop, dots,
// exclamation / question marks, colons, semicolons, closing brackets and
// quotes, per-mille signs). ASCII punctuation is WORD material and travels
// with its word already.
BOOL TxtBreaker::_IsPunctNoLineStart( unsigned int uCodePoint ) {
	switch ( uCodePoint ) {
	case 0x3001:   // ideographic comma
	case 0x3002:   // ideographic full stop
	case 0xFF0C:   // full-width comma
	case 0xFF0E:   // full-width full stop
	case 0xFF01:   // full-width exclamation
	case 0xFF1F:   // full-width question mark
	case 0xFF1A:   // full-width colon
	case 0xFF1B:   // full-width semicolon
	case 0xFF09:   // full-width right parenthesis
	case 0xFF3D:   // full-width right square bracket
	case 0xFF5D:   // full-width right curly bracket
	case 0x3015:   // right tortoise shell bracket
	case 0x3009:   // right angle bracket
	case 0x300B:   // right double angle bracket
	case 0x300D:   // right corner bracket
	case 0x300F:   // right white corner bracket
	case 0x3011:   // right black lenticular bracket
	case 0x3017:   // right white lenticular bracket
	case 0x3019:   // right white tortoise shell bracket
	case 0x301B:   // right white square bracket
	case 0x2019:   // right single quotation mark
	case 0x201D:   // right double quotation mark
	case 0x2030:   // per-mille sign
	case 0x2031:   // per-ten-thousand sign
		return TRUE;
	default:
		return FALSE;
	}
}

// kinsoku, the line-end rule: opening punctuation must not end a line - the
// matching opening forms of the table above.
BOOL TxtBreaker::_IsPunctNoLineEnd( unsigned int uCodePoint ) {
	switch ( uCodePoint ) {
	case 0xFF08:   // full-width left parenthesis
	case 0xFF3B:   // full-width left square bracket
	case 0xFF5B:   // full-width left curly bracket
	case 0x3014:   // left tortoise shell bracket
	case 0x3008:   // left angle bracket
	case 0x300A:   // left double angle bracket
	case 0x300C:   // left corner bracket
	case 0x300E:   // left white corner bracket
	case 0x3010:   // left black lenticular bracket
	case 0x3016:   // left white lenticular bracket
	case 0x3018:   // left white tortoise shell bracket
	case 0x301A:   // left white square bracket
	case 0x2018:   // left single quotation mark
	case 0x201C:   // left double quotation mark
		return TRUE;
	default:
		return FALSE;
	}
}

ENUMTXTSEGKIND TxtBreaker::GetCharKind( const TCHAR* szTxtData, unsigned int uCharCount, unsigned int uCharIndex, unsigned int& uCharUnitCount ) {
	TCHAR ch = szTxtData[ uCharIndex ];

	uCharUnitCount = 1;
	if ( IsHighSurrogate( ch ) ) {
		// a surrogate pair is one unit (an emoji and the like) and never
		// splits: it is WORD material whatever it encodes
		if ( ( uCharIndex + 1 < uCharCount ) && IsLowSurrogate( szTxtData[ uCharIndex + 1 ] ) )
			uCharUnitCount = 2;
		return TXTSEGKIND_WORD;
	}
	if ( IsLowSurrogate( ch ) )
		return TXTSEGKIND_WORD;   // a stray low surrogate keeps with the run
	unsigned int uCodePoint = ( unsigned int )ch;
	if ( _IsSpaceChar( uCodePoint ) )
		return TXTSEGKIND_SPACE;
	if ( _IsCjkChar( uCodePoint ) )
		return TXTSEGKIND_CJK;
	if ( _IsPunctNoLineStart( uCodePoint ) || _IsPunctNoLineEnd( uCodePoint ) )
		return TXTSEGKIND_PUNCT;
	return TXTSEGKIND_WORD;
}

void TxtBreaker::Break( const TCHAR* szTxtData, unsigned int uCharCount, seg_container_type& containerSeg ) {
	unsigned int uIndex = 0;
	unsigned int uBegin;
	unsigned int uUnitCount;
	unsigned int uNextUnitCount;
	ENUMTXTSEGKIND eKind;
	ENUMTXTSEGKIND eKindNext;
	TxtBreakSeg seg;

	containerSeg.clear();
	if ( !szTxtData || ( uCharCount == 0 ) )
		return;

	while ( uIndex < uCharCount ) {
		uUnitCount = 1;
		eKind = GetCharKind( szTxtData, uCharCount, uIndex, uUnitCount );
		uBegin = uIndex;
		uIndex += uUnitCount;
		if ( ( eKind != TXTSEGKIND_CJK ) && ( eKind != TXTSEGKIND_PUNCT ) ) {
			// a SPACE run merges with the spaces after it, a WORD run with
			// the non-CJK material after it; a kind change splits the run
			while ( uIndex < uCharCount ) {
				uNextUnitCount = 1;
				eKindNext = GetCharKind( szTxtData, uCharCount, uIndex, uNextUnitCount );
				if ( eKindNext != eKind )
					break;
				uIndex += uNextUnitCount;
			}
		}
		seg.m_uCharBegin = uBegin;
		seg.m_uCharEnd = uIndex;
		seg.m_eKind = eKind;
		seg.m_bNoLineStart = ( eKind == TXTSEGKIND_PUNCT ) && _IsPunctNoLineStart( ( unsigned int )szTxtData[ uBegin ] );
		seg.m_bNoLineEnd = ( eKind == TXTSEGKIND_PUNCT ) && _IsPunctNoLineEnd( ( unsigned int )szTxtData[ uBegin ] );
		containerSeg.push_back( seg );
	}
}
