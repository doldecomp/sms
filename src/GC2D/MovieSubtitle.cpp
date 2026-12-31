#include <GC2D/MovieSubtitle.hpp>
#include <stdio.h>
#include <macros.h>
#include <JSystem/J2D/J2DScreen.hpp>
#include <JSystem/J2D/J2DTextBox.hpp>
#include <JSystem/J2D/J2DOrthoGraph.hpp>
#include <JSystem/J2D/J2DPrint.hpp>
#include <System/THPRender.hpp>
#include <System/Application.hpp>
#include <version.h>

#if !defined(VERSION_GMSJ01) && !defined(VERSION_GMSJ01_01)
#include <JSystem/JSupport/JSUMemoryInputStream.hpp>
#include <JSystem/JSupport/JSUMemoryOutputStream.hpp>
#include <JSystem/JUtility/JUTColor.hpp>
#include <System/FlagManager.hpp>
#endif

// TODO: removeme

namespace {

const int cLongHeightMovieIdList[] = { 9, 20 };

bool is_longheight_movie(u32 param_1)
{
	const int* begin = cLongHeightMovieIdList;
	int count        = ARRAY_COUNT(cLongHeightMovieIdList);
	const int* i     = begin;
	const int* e     = begin + count;
	while (i != e && *i != param_1)
		++i;
	return i != e;
}

} // namespace

TMovieSubTitle::TMovieSubTitle(const TTHPRender* thpRender)
    : mThpRenderer(thpRender)
    , unk14(nullptr)
    , unk18(nullptr)
    , unk1C(nullptr)
{
}

void TMovieSubTitle::setupResource(const char* param_1, JKRArchive* param_2)
{
	char buffer[VERSION_SELECT(1024, GMSJ01(256), GMSE01(256))];

	bool longHeight = is_longheight_movie(SMSGetApplication()->getMovie());
	if (longHeight)
		unk14 = new J2DSetScreen("demo_1.blo", param_2);
	else
		unk14 = new J2DSetScreen("demo_2.blo", param_2);

	hide();

	unk18 = (J2DTextBox*)unk14->search('me_a');
	unk1C = (J2DTextBox*)unk14->search('me_b');

	// inline?
	memset(buffer, ' ', ARRAY_COUNT(buffer));
	buffer[ARRAY_COUNT(buffer) - 1] = '\0';
	unk18->setString(buffer);
	unk1C->setString(buffer);

	unk20 = new TMessageLoader;
	makeBmgName(buffer, ARRAY_COUNT(buffer), param_1);
	unk20->loadMessageData(buffer);

	unk24 = 0;
}

void TMovieSubTitle::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_MOVE)
		movement();

	if (cue & CUE_DRAW)
		draw(graphics);
}

void TMovieSubTitle::movement()
{
	if (mVisible)
		checkSubTitleOff();
	else
		checkSubTitleOn();
}

void TMovieSubTitle::checkSubTitleOff()
{
	int frame = mThpRenderer->getFrameNumber();
	if (getCurEntry()) {
		if (getCurEntry()->unk6 <= frame) {
			hide();
			++unk24;
		}
	}
}

void TMovieSubTitle::checkSubTitleOn()
{
	int frame = mThpRenderer->getFrameNumber();
	if (getCurEntry()) {
		if (getCurEntry()->unk4 <= frame)
			show();
	}
}

void TMovieSubTitle::show()
{
	mVisible = true;
	unk14->show();
	setCurMessage();
}

void TMovieSubTitle::hide()
{
	mVisible = false;
	unk14->hide();
}

const JMSMesgEntry* TMovieSubTitle::getCurEntry() const
{
#if !defined(VERSION_GMSJ01) && !defined(VERSION_GMSJ01_01)
	if (unk20->getMessageNum() <= unk24
	    || !TFlagManager::getInstance()->getFlag(MSF_SUBTITLES))
		return nullptr;
#else
	if (unk20->getMessageNum() <= unk24)
		return nullptr;
#endif

	return unk20->getMessageEntry(unk24);
}

void TMovieSubTitle::setCurMessage()
{
	const char* msg
	    = (const char*)(unk20->getMessageData() + getCurEntry()->unk0);

#if defined(VERSION_GMSP01) || defined(VERSION_GMSP01_NX)
	JSUMemoryInputStream in(msg, 0x400);
	JSUMemoryOutputStream out(unk18->getStringPtr(), 0x400);

	while (in.getAvailable() && out.getAvailable()) {
		u8 c = in.read8b();

		char buffer[256];
		JUtility::TColor color;
		switch (c) {
		case 0x1A:
			in.skip(in.read8b() - 2);
			continue;
		case '\0':
			out << c;
			return;
		case '\n':
			out << c;
			continue;
		}

		bool colored = true;
		switch (c) {
		case '@':
			color.set(100, 255, 100, 255);
			break;
		case '#':
			color.set(255, 160, 100, 255);
			break;
		case '%':
			color.set(255, 255, 0, 255);
			break;
		case '<':
		case '+':
		case '>':
		case 0xA5:
			color.set(220, 220, 220, 255);
			break;
		case '$':
			color.set(110, 230, 255, 255);
			break;
		case '*':
			color.set(220, 220, 220, 255);
			break;
		default:
			colored = false;
			break;
		}

		if (colored) {
			// clang-format off
			snprintf(buffer, 255,
				J2DPRINT_GRADIENT_MODE(0)
				J2DPRINT_CHAR_COLOR("%02x%02x%02x")
				J2DPRINT_CHAR_SPACING(3)
				J2DPRINT_CURSOR_DOWN(4),
				color.r, color.g, color.b);
			// clang-format on
			out.write(buffer, 29);
		}

		out << c;

		if (colored) {
			// clang-format off
			snprintf(buffer, 255,
				J2DPRINT_GRADIENT_MODE(0)
				J2DPRINT_CHAR_COLOR_RESET
				J2DPRINT_FONT_WIDTH_RESET
				J2DPRINT_FONT_HEIGHT_RESET
				J2DPRINT_CHAR_SPACING_RESET
				J2DPRINT_CURSOR_UP(4)
				J2DPRINT_GRADIENT_MODE(1));
			// clang-format on
			out.write(buffer, 30);
		}
	}

	snprintf(unk1C->getStringPtr(), 0x400, "%s", unk18->getStringPtr());
#else
	snprintf(unk18->getStringPtr(), 256, "%s", msg);
	snprintf(unk1C->getStringPtr(), 256, "%s", msg);
#endif
}

void TMovieSubTitle::makeBmgName(char* buffer, int, const char* param_3)
{
	sprintf(buffer, "/subtitle/%s", param_3);
	char* it = strrchr(buffer, '.');
	strcpy(it, ".bmg");
}

void TMovieSubTitle::draw(JDrama::TGraphics* param_1)
{
	J2DOrthoGraph graph(param_1->getViewport());
	graph.setup2D();
	unk14->draw(0, 0, &graph);
}
