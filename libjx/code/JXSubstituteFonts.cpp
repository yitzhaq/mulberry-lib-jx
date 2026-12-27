/******************************************************************************
 JXSubstituteFonts.cpp

	Draws the characters that a font does not have.  Each one is taken from
	the installed font that is the closest match, or, for emoji, from the
	color font if there is one.

	A character that no installed font has is drawn as the text for it, or
	as its code.  One that only controls the layout of the text is not drawn.

	Copyright (c) 2026 Mulberry contributors. All rights reserved.

 ******************************************************************************/

#include <JXStdInc.h>

#ifdef _J_USE_XFT

#include <JXSubstituteFonts.h>
#include <JString.h>
#include <JString16.h>
#include <harfbuzz/hb.h>
#include <harfbuzz/hb-ft.h>
#include <stdio.h>
#include <string.h>
#include <jAssert.h>

const int kFirstColorXftVersion = 20305;	// older ones stop with an X error

const JSize kFoundFontCount = 1024;
const int kMaxGlyphMemory   = 4 * 1024 * 1024;	// Chinese has thousands of characters

const FcChar32 kFirstEmojiPlane = 0x1f000;
const FcChar32 kTextSelector    = 0xfe0e;
const FcChar32 kEmojiSelector   = 0xfe0f;
const FcChar32 kEuroSign        = 0x20ac;

// characters in the first 64k that are emoji unless kTextSelector follows

struct CharRange
{
	JCharacter16	first;
	JCharacter16	last;
};

static const CharRange kEmojiRange[] =
{
	{ 0x231a, 0x231b }, { 0x23e9, 0x23ec }, { 0x23f0, 0x23f0 }, { 0x23f3, 0x23f3 },
	{ 0x25fd, 0x25fe }, { 0x2614, 0x2615 }, { 0x2648, 0x2653 }, { 0x267f, 0x267f },
	{ 0x2693, 0x2693 }, { 0x26a1, 0x26a1 }, { 0x26aa, 0x26ab }, { 0x26bd, 0x26be },
	{ 0x26c4, 0x26c5 }, { 0x26ce, 0x26ce }, { 0x26d4, 0x26d4 }, { 0x26ea, 0x26ea },
	{ 0x26f2, 0x26f3 }, { 0x26f5, 0x26f5 }, { 0x26fa, 0x26fa }, { 0x26fd, 0x26fd },
	{ 0x2705, 0x2705 }, { 0x270a, 0x270b }, { 0x2728, 0x2728 }, { 0x274c, 0x274c },
	{ 0x274e, 0x274e }, { 0x2753, 0x2755 }, { 0x2757, 0x2757 }, { 0x2795, 0x2797 },
	{ 0x27b0, 0x27b0 }, { 0x27bf, 0x27bf }, { 0x2b1b, 0x2b1c }, { 0x2b50, 0x2b50 },
	{ 0x2b55, 0x2b55 }
};

// characters that only control layout

static const CharRange kInvisibleRange[] =
{
	{ 0x00ad, 0x00ad }, { 0x034f, 0x034f }, { 0x061c, 0x061c }, { 0x200b, 0x200f },
	{ 0x2028, 0x202e }, { 0x2060, 0x206f }, { 0xd800, 0xdfff }, { 0xfe00, 0xfe0f },
	{ 0xfeff, 0xfeff }
};

/******************************************************************************
 IsInRange (static private)

 ******************************************************************************/

static JBoolean
IsInRange
	(
	const FcChar32		c,
	const CharRange*	range,
	const JSize			count
	)
{
	for (JIndex i=0; i<count; i++)
		{
		if (c <= range[i].last)
			{
			return JI2B( range[i].first <= c );
			}
		}

	return kJFalse;
}

/******************************************************************************
 IsInvisible (static private)

 ******************************************************************************/

static JBoolean
IsInvisible
	(
	const FcChar32 c
	)
{
	return JI2B( IsInRange(c, kInvisibleRange, sizeof(kInvisibleRange)/sizeof(CharRange)) ||
				 (0xe0000 <= c && c < 0xe1000) );
}

/******************************************************************************
 GetFirstCharacter (static private)

	Returns the first character and how many values it is stored as.

 ******************************************************************************/

static FcChar32
GetFirstCharacter
	(
	const JCharacter16*	str,
	const JSize			charCount,
	JSize*				length
	)
{
	if (charCount > 1 && JIsCharacterPair(str[0], str[1]))
		{
		*length = 2;
		return 0x10000 + ((str[0] - 0xd800) << 10) + (str[1] - 0xdc00);
		}
	else
		{
		*length = 1;
		return str[0];
		}
}

/******************************************************************************
 ComposeLetter (static private)

	Returns the single character for a letter that is followed by its
	accents, or 0 if there is none.

 ******************************************************************************/

static JCharacter16
ComposeLetter
	(
	const JCharacter16*	str,
	const JSize			charCount
	)
{
	hb_codepoint_t c = str[0];
	for (JIndex i=1; i<charCount; i++)
		{
		if (!hb_unicode_compose(hb_unicode_funcs_get_default(), c, str[i], &c))
			{
			return 0;
			}
		}

	return (c <= 0xffff ? c : 0);
}

/******************************************************************************
 GetCode (static private)

	Returns the text for a character that cannot be drawn.

 ******************************************************************************/

static JString
GetCode
	(
	const FcChar32 c
	)
{
	char code[16];
	snprintf(code, sizeof(code), "[U+%04X]", (unsigned int) c);
	return JString(code);
}

/******************************************************************************
 GetEndian (static private)

 ******************************************************************************/

static FcEndian
GetEndian()
{
	const JCharacter16 test = 0x00FF;
	return (((const char*) &test)[0] == 0x00 ? FcEndianBig : FcEndianLittle);
}

/******************************************************************************
 Constructor

 ******************************************************************************/

JXSubstituteFonts::JXSubstituteFonts
	(
	Display*			display,
	XftFont*			font,
	const JCharacter*	name,
	const JSize			size,
	const JFontStyle&	style
	)
{
	itsDisplay = display;
	itsFont    = font;

	itsPattern = XftPatternCreate();
	XftPatternAddString(itsPattern, XFT_FAMILY, name);
	XftPatternAddDouble(itsPattern, XFT_SIZE, size);
	XftPatternAddInteger(itsPattern, XFT_WEIGHT, style.bold ? XFT_WEIGHT_BOLD : XFT_WEIGHT_MEDIUM);
	XftPatternAddInteger(itsPattern, XFT_SLANT, style.italic ? XFT_SLANT_ITALIC : XFT_SLANT_ROMAN);
	XftPatternAddInteger(itsPattern, XFT_MAX_GLYPH_MEMORY, kMaxGlyphMemory);
	FcConfigSubstitute(NULL, itsPattern, FcMatchPattern);
	XftDefaultSubstitute(itsDisplay, DefaultScreen(itsDisplay), itsPattern);

	FcResult result;
	itsFontSet     = FcFontSort(NULL, itsPattern, FcTrue, NULL, &result);
	itsSubstitutes = NULL;
	if (itsFontSet != NULL && itsFontSet->nfont > 0)
		{
		itsSubstitutes = new XftFont* [ itsFontSet->nfont ];
		assert( itsSubstitutes != NULL );
		memset(itsSubstitutes, 0, itsFontSet->nfont * sizeof(XftFont*));
		}

	itsFoundFonts = new FoundFont [ kFoundFontCount ];
	assert( itsFoundFonts != NULL );
	memset(itsFoundFonts, 0, kFoundFontCount * sizeof(FoundFont));

	itsColorShaper = NULL;
	itsShapeBuffer = NULL;
	itsColorFont   = OpenColorFont(itsDisplay, size);
	if (itsColorFont != NULL)
		{
		itsColorShaper = hb_ft_font_create_referenced(XftLockFace(itsColorFont));
		XftUnlockFace(itsColorFont);
		itsShapeBuffer = hb_buffer_create();
		}
}

/******************************************************************************
 Destructor

 ******************************************************************************/

JXSubstituteFonts::~JXSubstituteFonts()
{
	if (itsColorFont != NULL)
		{
		hb_buffer_destroy(itsShapeBuffer);
		hb_font_destroy(itsColorShaper);
		XftFontClose(itsDisplay, itsColorFont);
		}

	if (itsFontSet != NULL)
		{
		for (int i=0; i<itsFontSet->nfont; i++)
			{
			if (itsSubstitutes[i] != NULL)
				{
				XftFontClose(itsDisplay, itsSubstitutes[i]);
				}
			}
		delete [] itsSubstitutes;
		FcFontSetDestroy(itsFontSet);
		}

	delete [] itsFoundFonts;
	XftPatternDestroy(itsPattern);
}

/******************************************************************************
 OpenColorFont (static)

	Returns NULL if there is no installed emoji font in color that Xft can
	draw.  The caller must close the font.

 ******************************************************************************/

XftFont*
JXSubstituteFonts::OpenColorFont
	(
	Display*	display,
	const JSize	size
	)
{
	if (XftGetVersion() < kFirstColorXftVersion)
		{
		return NULL;
		}

	const double rawSize = size;
	XftFont* font = XftFontOpen(display, DefaultScreen(display),
								XFT_FAMILY, XftTypeString, "emoji",
								FC_COLOR, XftTypeBool, FcTrue,
								XFT_SIZE, XftTypeDouble, rawSize, (char*) 0);
	if (font == NULL)
		{
		return NULL;
		}

	// Xft only draws color from pictures of a fixed size

	FT_Face face        = XftLockFace(font);
	const JBoolean isOK = JI2B( face != NULL && FT_HAS_COLOR(face) && FT_HAS_FIXED_SIZES(face) &&
								XftCharExists(display, font, 0x1f600) );
	if (face != NULL)
		{
		XftUnlockFace(font);
		}

	if (!isOK)
		{
		XftFontClose(display, font);
		font = NULL;
		}

	return font;
}

/******************************************************************************
 IsRequired16 (static)

	Returns kJFalse if every character is one that all fonts have.

 ******************************************************************************/

JBoolean
JXSubstituteFonts::IsRequired16
	(
	const JCharacter16*	str,
	const JSize			charCount
	)
{
	for (JIndex i=0; i<charCount; i++)
		{
		if (str[i] >= 0x100 || str[i] == 0xad)
			{
			return kJTrue;
			}
		}

	return kJFalse;
}

/******************************************************************************
 GetPrintText (static)

	Returns the text with only characters of iso-8859-1.

 ******************************************************************************/

JString
JXSubstituteFonts::GetPrintText
	(
	const JCharacter16*	str,
	const JSize			charCount,
	const TextFn		textFn
	)
{
	JString result;

	JSize length = 0;
	for (JSize offset=0; offset<charCount; offset+=length)
		{
		length = JGetCharacterLength(str + offset, charCount - offset);

		JSize firstLength;
		const FcChar32 c = GetFirstCharacter(str + offset, length, &firstLength);

		// find the letter without accents

		hb_codepoint_t letter = ComposeLetter(str + offset, length);
		if (letter == 0)
			{
			letter = c;
			}
		hb_codepoint_t base, accent;
		while (letter >= 0x100 &&
			   hb_unicode_decompose(hb_unicode_funcs_get_default(), letter, &base, &accent))
			{
			letter = base;
			}

		JString text;
		if (IsInvisible(c))
			{
			continue;
			}
		else if (c >= 0x100 && textFn != NULL && textFn(str + offset, length, &text))
			{
			result += text;
			}
		else if (letter < 0x100)
			{
			const JCharacter16 l = letter;
			result += JString16(&l, 1).ToUTF8();
			}
		else if (c == kEuroSign)
			{
			result += "EUR";
			}
		else
			{
			result += GetCode(c);
			}
		}

	return result;
}

/******************************************************************************
 DrawString16

	Returns the width of the string.  Only measures it if draw is NULL.

 ******************************************************************************/

JSize
JXSubstituteFonts::DrawString16
	(
	XftDraw*			draw,
	const XftColor*		color,
	const JCoordinate	x,
	const JCoordinate	y,
	const JCharacter16*	str,
	const JSize			charCount,
	const EmojiStyle	emojiStyle,
	const TextFn		textFn
	)
{
	JSize width  = 0;
	JSize offset = 0;
	while (offset < charCount)
		{
		XGlyphInfo extents;

		JString text;
		JSize count   = charCount - offset;
		XftFont* font = GetFont(str + offset, &count, emojiStyle, textFn, &text);
		if (font == NULL)
			{
			const FcChar8* s = (const FcChar8*) text.GetCString();
			const int length = text.GetLength();
			if (draw != NULL)
				{
				XftDrawStringUtf8(draw, color, itsFont, x + width, y, s, length);
				}
			XftTextExtentsUtf8(itsDisplay, itsFont, s, length, &extents);
			width += extents.xOff;
			}
		else if (font == itsColorFont)
			{
			width += DrawColorCharacter(draw, color, x + width, y, str + offset, count);
			}
		else
			{
			// include all that follow from the same font

			while (offset + count < charCount)
				{
				JSize nextCount = charCount - offset - count;
				if (GetFont(str + offset + count, &nextCount, emojiStyle, textFn, &text) != font)
					{
					break;
					}
				count += nextCount;
				}

			const FcChar8* s = (const FcChar8*) (str + offset);
			const int length = count * sizeof(JCharacter16);
			if (draw != NULL)
				{
				XftDrawStringUtf16(draw, color, font, x + width, y, s, GetEndian(), length);
				}
			XftTextExtentsUtf16(itsDisplay, font, s, GetEndian(), length, &extents);
			width += extents.xOff;
			}

		offset += count;
		}

	return width;
}

/******************************************************************************
 GetFont (private)

	Returns the font for the first character, and how much of the string it
	is.  Returns NULL if text should be drawn instead.

 ******************************************************************************/

XftFont*
JXSubstituteFonts::GetFont
	(
	const JCharacter16*	str,
	JSize*				charCount,
	const EmojiStyle	emojiStyle,
	const TextFn		textFn,
	JString*			text
	)
{
	JSize firstLength;
	const JSize fullLength = JGetCharacterLength(str, *charCount);
	const FcChar32 c       = GetFirstCharacter(str, *charCount, &firstLength);

	*charCount = fullLength;
	if (fullLength == 1 && c < 0x100 && c != 0xad)
		{
		return itsFont;
		}
	else if (emojiStyle == kPrintText)
		{
		*text = GetPrintText(str, fullLength, textFn);
		return NULL;
		}
	else if (emojiStyle == kTextEmoji && textFn != NULL && textFn(str, fullLength, text))
		{
		return NULL;
		}

	const FcChar32 selector = (fullLength > firstLength ? str[firstLength] : 0);
	if (emojiStyle == kColorEmoji && itsColorFont != NULL && selector != kTextSelector &&
		(c >= kFirstEmojiPlane || selector == kEmojiSelector ||
		 IsInRange(c, kEmojiRange, sizeof(kEmojiRange)/sizeof(CharRange))) &&
		XftCharExists(itsDisplay, itsColorFont, c))
		{
		return itsColorFont;
		}

	if (fullLength > firstLength && JIsCombiningMark(selector))
		{
		const JCharacter16 letter = ComposeLetter(str, fullLength);
		if (letter != 0 && XftCharExists(itsDisplay, itsFont, letter))
			{
			*text = JString16(&letter, 1).ToUTF8();
			return NULL;
			}
		}

	// other fonts do not have the combinations

	*charCount = firstLength;
	if (IsInvisible(c))
		{
		text->Clear();
		return NULL;
		}

	XftFont* font = itsFont;
	if (!XftCharExists(itsDisplay, itsFont, c))
		{
		font = GetSubstitute(c);
		if (font == NULL && textFn != NULL && textFn(str, fullLength, text))
			{
			*charCount = fullLength;
			}
		else if (font == NULL)
			{
			*text = GetCode(c);
			}
		}

	return font;
}

/******************************************************************************
 GetSubstitute (private)

	Returns NULL if no font has the character.  Searching all the fonts is
	slow, so the results are remembered.

 ******************************************************************************/

XftFont*
JXSubstituteFonts::GetSubstitute
	(
	const FcChar32 c
	)
{
	FoundFont* found = itsFoundFonts + (c % kFoundFontCount);
	if (found->c != c)
		{
		found->font = FindSubstitute(c);
		found->c    = c;
		}

	return found->font;
}

/******************************************************************************
 FindSubstitute (private)

 ******************************************************************************/

XftFont*
JXSubstituteFonts::FindSubstitute
	(
	const FcChar32 c
	)
{
	const int count = (itsFontSet != NULL ? itsFontSet->nfont : 0);
	for (int i=0; i<count; i++)
		{
		FcPattern* pattern = itsFontSet->fonts[i];

		// emoji from a color font are handled separately

		FcCharSet* charSet;
		FcBool isColor = FcFalse;
		if ((FcPatternGetBool(pattern, FC_COLOR, 0, &isColor) == FcResultMatch && isColor) ||
			FcPatternGetCharSet(pattern, FC_CHARSET, 0, &charSet) != FcResultMatch ||
			!FcCharSetHasChar(charSet, c))
			{
			continue;
			}

		if (itsSubstitutes[i] == NULL)
			{
			FcPattern* p      = FcFontRenderPrepare(NULL, itsPattern, pattern);
			itsSubstitutes[i] = XftFontOpenPattern(itsDisplay, p);
			if (itsSubstitutes[i] == NULL)
				{
				FcPatternDestroy(p);
				continue;
				}
			}

		return itsSubstitutes[i];
		}

	return NULL;
}

/******************************************************************************
 DrawColorCharacter (private)

	Several characters can be joined into one picture, e.g. a flag.  Only
	the font knows which.

 ******************************************************************************/

JSize
JXSubstituteFonts::DrawColorCharacter
	(
	XftDraw*			draw,
	const XftColor*		color,
	const JCoordinate	x,
	const JCoordinate	y,
	const JCharacter16*	str,
	const JSize			charCount
	)
{
	hb_buffer_clear_contents(itsShapeBuffer);
	hb_buffer_add_utf16(itsShapeBuffer, str, charCount, 0, charCount);
	hb_buffer_guess_segment_properties(itsShapeBuffer);

	XftLockFace(itsColorFont);
	hb_shape(itsColorShaper, itsShapeBuffer, NULL, 0);
	XftUnlockFace(itsColorFont);

	unsigned int count;
	const hb_glyph_info_t* info = hb_buffer_get_glyph_infos(itsShapeBuffer, &count);

	JSize width = 0;
	for (unsigned int i=0; i<count; i++)
		{
		const FT_UInt glyph = info[i].codepoint;
		if (draw != NULL)
			{
			XftDrawGlyphs(draw, color, itsColorFont, x + width, y, &glyph, 1);
			}

		XGlyphInfo extents;
		XftGlyphExtents(itsDisplay, itsColorFont, &glyph, 1, &extents);
		width += extents.xOff;
		}

	return width;
}

#endif
