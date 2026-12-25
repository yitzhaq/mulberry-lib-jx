/******************************************************************************
 JXAcceptLicenseDialog.cpp

	BASE CLASS = JXDialogDirector

	Copyright © 1996 by John Lindal. All rights reserved.

 ******************************************************************************/

#include <JXStdInc.h>
#include <JXAcceptLicenseDialog.h>
#include <JXWindow.h>
#include <JXTextButton.h>
#include <JXScrollbarSet.h>
#include <JXStaticText.h>
#include <jGlobals.h>
#include <jAssert.h>

/******************************************************************************
 Constructor

 ******************************************************************************/

JXAcceptLicenseDialog::JXAcceptLicenseDialog
	(
	JXDirector* supervisor
	)
	:
	JXDialogDirector(supervisor, kJFalse)
{
	BuildWindow();
}

/******************************************************************************
 Destructor

 ******************************************************************************/

JXAcceptLicenseDialog::~JXAcceptLicenseDialog()
{
}

/******************************************************************************
 BuildWindow (private)

 ******************************************************************************/

void
JXAcceptLicenseDialog::BuildWindow()
{
// begin JXLayout

    JXWindow* window = new JXWindow(this, JXWindow::ScaleLayout(510),JXWindow::ScaleLayout(570), "");
    assert( window != NULL );
    SetWindow(window);

    JXTextButton* noButton =
        new JXTextButton(JGetString("noButton::JXAcceptLicenseDialog::JXLayout"), window,
                    JXWidget::kFixedRight, JXWidget::kFixedBottom,
                    JXWidget::ScaleLayout(310),JXWidget::ScaleLayout(540), JXWidget::ScaleLayoutSpan(310,100),JXWidget::ScaleLayoutSpan(540,20));
    assert( noButton != NULL );

    JXTextButton* yesButton =
        new JXTextButton(JGetString("yesButton::JXAcceptLicenseDialog::JXLayout"), window,
                    JXWidget::kFixedLeft, JXWidget::kFixedBottom,
                    JXWidget::ScaleLayout(100),JXWidget::ScaleLayout(540), JXWidget::ScaleLayoutSpan(100,100),JXWidget::ScaleLayoutSpan(540,20));
    assert( yesButton != NULL );

    JXScrollbarSet* scrollbarSet =
        new JXScrollbarSet(window,
                    JXWidget::kHElastic, JXWidget::kVElastic,
                    JXWidget::ScaleLayout(20),JXWidget::ScaleLayout(20), JXWidget::ScaleLayoutSpan(20,470),JXWidget::ScaleLayoutSpan(20,500));
    assert( scrollbarSet != NULL );

// end JXLayout

	window->SetTitle("License");
	window->LockCurrentMinSize();
	window->PlaceAsDialogWindow();

	SetButtons(yesButton, noButton);

	JXStaticText* text =
		new JXStaticText(JGetString("LICENSE"), kJTrue, kJFalse,
						 scrollbarSet, scrollbarSet->GetScrollEnclosure(),
						 JXWidget::kHElastic, JXWidget::kVElastic, 0,0, 100,100);
	assert( text != NULL );
	text->FitToEnclosure();
	text->SetBackColor(text->GetFocusColor());
}
