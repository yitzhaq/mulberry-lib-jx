/******************************************************************************
 JXVarLenPGDirector.cpp

	BASE CLASS = JXPGDirectorBase

	Copyright © 1996 by Glenn W. Bach. All rights reserved.
	Copyright © 1997 by John Lindal. All rights reserved.

 ******************************************************************************/

#include <JXStdInc.h>
#include <JXVarLenPGDirector.h>
#include <JXProgressDisplay.h>
#include <JXWindow.h>
#include <JXTextButton.h>
#include <JXStaticText.h>
#include <jGlobals.h>
#include <jAssert.h>

/******************************************************************************
 Constructor

 ******************************************************************************/

JXVarLenPGDirector::JXVarLenPGDirector
	(
	JXDirector*			supervisor,
	JXProgressDisplay*	pg,
	const JCharacter*	message,
	const JBoolean		allowCancel
	)
	:
	JXPGDirectorBase(supervisor)
{
	BuildWindow(pg, message, allowCancel);
}

/******************************************************************************
 Destructor

 ******************************************************************************/

JXVarLenPGDirector::~JXVarLenPGDirector()
{
}

/******************************************************************************
 BuildWindow (private)

 ******************************************************************************/

void
JXVarLenPGDirector::BuildWindow
	(
	JXProgressDisplay*	pg,
	const JCharacter*	message,
	const JBoolean		allowCancel
	)
{
// begin JXLayout

    JXWindow* window = new JXWindow(this, JXWindow::ScaleLayout(270),JXWindow::ScaleLayout(80), "");
    assert( window != NULL );
    SetWindow(window);

    JXTextButton* cancelButton =
        new JXTextButton(JGetString("cancelButton::JXVarLenPGDirector::JXLayout"), window,
                    JXWidget::kFixedRight, JXWidget::kFixedBottom,
                    JXWidget::ScaleLayout(190),JXWidget::ScaleLayout(40), JXWidget::ScaleLayoutSpan(190,60),JXWidget::ScaleLayoutSpan(40,20));
    assert( cancelButton != NULL );
    cancelButton->SetShortcuts(JGetString("cancelButton::JXVarLenPGDirector::shortcuts::JXLayout"));

    JXStaticText* text =
        new JXStaticText(JGetString("text::JXVarLenPGDirector::JXLayout"), window,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(20),JXWidget::ScaleLayout(10), JXWidget::ScaleLayoutSpan(20,230),JXWidget::ScaleLayoutSpan(10,20));
    assert( text != NULL );

    JXStaticText* counter =
        new JXStaticText(JGetString("counter::JXVarLenPGDirector::JXLayout"), window,
                    JXWidget::kHElastic, JXWidget::kFixedBottom,
                    JXWidget::ScaleLayout(60),JXWidget::ScaleLayout(40), JXWidget::ScaleLayoutSpan(60,100),JXWidget::ScaleLayoutSpan(40,20));
    assert( counter != NULL );

// end JXLayout

	Init(window, text, message, allowCancel, cancelButton);

	pg->SetItems(cancelButton, counter, NULL);
}
