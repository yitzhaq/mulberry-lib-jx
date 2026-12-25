/******************************************************************************
 JXTipOfTheDayDialog.cpp

	Parses and displays the contents of the TIP_OF_THE_DAY string resource.
	The tips are HTML, and they are separated by <div>.

	If desired, a "Show tips at startup" checkbox can be displayed.  This
	is off by default since it merely annoys most users.  If the checkbox
	is displayed, the dialog will broadcast the result when it is closed.

	BASE CLASS = JXDialogDirector

	Copyright © 2005 by John Lindal. All rights reserved.

 ******************************************************************************/

#include <JXStdInc.h>
#include "JXTipOfTheDayDialog.h"
#include "JXDisplay.h"
#include "JXWindow.h"
#include "JXTextButton.h"
#include "JXTextCheckbox.h"
#include "JXScrollbarSet.h"
#include "JXStaticText.h"
#include "JXImageWidget.h"
#include "JXFlatRect.h"
#include "JXImage.h"
#include "JXColormap.h"
#include "jXGlobals.h"
#include <JKLRand.h>
#include <sstream>
#include <jAssert.h>

static const JCharacter* kStringID  = "TIP_OF_THE_DAY";
static const JCharacter* kDelimiter = "<div>";

// JBroadcaster message types

const JCharacter* JXTipOfTheDayDialog::kShowAtStartup = "ShowAtStartup::JXTipOfTheDayDialog";

/******************************************************************************
 Constructor

 ******************************************************************************/

JXTipOfTheDayDialog::JXTipOfTheDayDialog
	(
	const JBoolean showStartupCB,
	const JBoolean showAtStartup
	)
	:
	JXDialogDirector(JXGetPersistentWindowOwner(), kJFalse)
{
	itsTipList = new JPtrArray<JString>(JPtrArrayT::kDeleteAll);
	assert( itsTipList != NULL );

	itsTipIndex = 1;

	BuildWindow(showStartupCB, showAtStartup);
	ParseTips();
}

/******************************************************************************
 Destructor

 ******************************************************************************/

JXTipOfTheDayDialog::~JXTipOfTheDayDialog()
{
	delete itsTipList;
}

/******************************************************************************
 BuildWindow (private)

 ******************************************************************************/

#include <jx_tip_of_the_day.xpm>

void
JXTipOfTheDayDialog::BuildWindow
	(
	const JBoolean showStartupCB,
	const JBoolean showAtStartup
	)
{
// begin JXLayout

    JXWindow* window = new JXWindow(this, JXWindow::ScaleLayout(410),JXWindow::ScaleLayout(260), "");
    assert( window != NULL );
    SetWindow(window);

    JXFlatRect* sideBar =
        new JXFlatRect(window,
                    JXWidget::kFixedLeft, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(10,50),JXWidget::ScaleLayoutSpan(10,200));
    assert( sideBar != NULL );
    sideBar->SetColor((GetColormap())->GetInactiveLabelColor());

    itsCloseButton =
        new JXTextButton(JGetString("itsCloseButton::JXTipOfTheDayDialog::JXLayout"), window,
                    JXWidget::kFixedRight, JXWidget::kFixedBottom,
                    JXWidget::ScaleLayout(340),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(340,60),JXWidget::ScaleLayoutSpan(225,20));
    assert( itsCloseButton != NULL );

    itsNextTipButton =
        new JXTextButton(JGetString("itsNextTipButton::JXTipOfTheDayDialog::JXLayout"), window,
                    JXWidget::kFixedRight, JXWidget::kFixedBottom,
                    JXWidget::ScaleLayout(260),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(260,60),JXWidget::ScaleLayoutSpan(225,20));
    assert( itsNextTipButton != NULL );
    itsNextTipButton->SetShortcuts(JGetString("itsNextTipButton::JXTipOfTheDayDialog::shortcuts::JXLayout"));

    JXImageWidget* icon =
        new JXImageWidget(sideBar,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayoutSpan(10,10),JXWidget::ScaleLayoutSpan(10,15), JXWidget::ScaleLayoutSpan(20,30),JXWidget::ScaleLayoutSpan(25,30));
    assert( icon != NULL );

    JXScrollbarSet* scrollbarSet =
        new JXScrollbarSet(window,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(60),JXWidget::ScaleLayout(60), JXWidget::ScaleLayoutSpan(60,340),JXWidget::ScaleLayoutSpan(60,150));
    assert( scrollbarSet != NULL );

    JXStaticText* title =
        new JXStaticText(JGetString("title::JXTipOfTheDayDialog::JXLayout"), window,
                    JXWidget::kHElastic, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(60),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(60,340),JXWidget::ScaleLayoutSpan(10,50));
    assert( title != NULL );

    itsShowAtStartupCB =
        new JXTextCheckbox(JGetString("itsShowAtStartupCB::JXTipOfTheDayDialog::JXLayout"), window,
                    JXWidget::kFixedLeft, JXWidget::kFixedBottom,
                    JXWidget::ScaleLayout(10),JXWidget::ScaleLayout(225), JXWidget::ScaleLayoutSpan(10,140),JXWidget::ScaleLayoutSpan(225,20));
    assert( itsShowAtStartupCB != NULL );

// end JXLayout

	window->SetTitle("Tip of the Day");
	window->LockCurrentMinSize();
	window->PlaceAsDialogWindow();

	JXDisplay* display = GetDisplay();
	JXImage* wIcon     = new JXImage(display, display->GetColormap(), jx_tip_of_the_day);
	assert( wIcon != NULL );
	window->SetIcon(wIcon);

	sideBar->SetColor((GetColormap())->GetGray50Color());
	icon->SetXPM(jx_tip_of_the_day, (GetColormap())->GetGray50Color());

	title->SetBorderWidth(kJXDefaultBorderWidth);
	title->TESetLeftMarginWidth(5);
	title->SetBackColor(title->GetFocusColor());
	title->JTextEditor::SetFont(1, title->GetTextLength(), "Times",
				    18,	JFontStyle(kJTrue, kJFalse, 0, kJFalse),
				    JTextEditor::kAlignLeft, kJTrue);
	title->SetCaretLocation(1);
	title->Paste("\n");

	itsText =
		new JXStaticText("", kJTrue, kJFalse,
						 scrollbarSet, scrollbarSet->GetScrollEnclosure(),
						 JXWidget::kHElastic, JXWidget::kVElastic, 0,0, 100,100);
	assert( itsText != NULL );
	itsText->FitToEnclosure();
	itsText->TESetLeftMarginWidth(5);
	itsText->SetBackColor(itsText->GetFocusColor());

	itsShowAtStartupCB->SetVisible(showStartupCB);
	itsShowAtStartupCB->SetState(showAtStartup);

	ListenTo(itsNextTipButton);
	ListenTo(itsCloseButton);
}

/******************************************************************************
 Receive (virtual protected)

 ******************************************************************************/

void
JXTipOfTheDayDialog::Receive
	(
	JBroadcaster*	sender,
	const Message&	message
	)
{
	if (sender == itsNextTipButton && message.Is(JXButton::kPushed))
		{
		itsTipIndex++;
		if (!itsTipList->IndexValid(itsTipIndex))
			{
			itsTipIndex = 1;
			}
		DisplayTip();
		}

	else if (sender == itsCloseButton && message.Is(JXButton::kPushed))
		{
		if (itsShowAtStartupCB->IsVisible())
			{
			Broadcast(ShowAtStartup(itsShowAtStartupCB->IsChecked()));
			}
		Close();
		}

	else
		{
		JXDialogDirector::Receive(sender, message);
		}
}

/******************************************************************************
 ParseTips (private)

 ******************************************************************************/

static JKLRand theRandomGenerator;

void
JXTipOfTheDayDialog::ParseTips()
{
	const JString& data = JGetString(kStringID);

	itsTipList->CleanOut();

	const JSize len = strlen(kDelimiter);

	JIndex j = 1, i = j;
	while (data.LocateNextSubstring(kDelimiter, &j))
		{
		if (j > i)
			{
			AddTip(data.GetSubstring(i, j-1));
			}

		j += len;
		i  = j;
		}

	if (i <= data.GetLength())
		{
		AddTip(data.GetSubstring(i, data.GetLength()));
		}

	assert( !itsTipList->IsEmpty() );

	itsTipIndex = theRandomGenerator.UniformLong(1, itsTipList->GetElementCount());
	DisplayTip();
}

/******************************************************************************
 AddTip (private)

 ******************************************************************************/

void
JXTipOfTheDayDialog::AddTip
	(
	JString tip
	)
{
	tip.TrimWhitespace();
	if (tip.IsEmpty())
		{
		return;
		}

	JString* s = new JString(tip);
	assert( s != NULL );
	itsTipList->Append(s);
}

/******************************************************************************
 DisplayTip (private)

 ******************************************************************************/

void
JXTipOfTheDayDialog::DisplayTip()
{
	const JString* s = itsTipList->NthElement(itsTipIndex);
	const std::string s1(*s);
	std::istringstream input(s1);
	itsText->ReadHTML(input);
	itsText->SetCaretLocation(1);
	itsText->Paste("\n");
}
