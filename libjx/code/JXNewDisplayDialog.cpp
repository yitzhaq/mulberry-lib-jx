/******************************************************************************
 JXNewDisplayDialog.cpp

	BASE CLASS = JXDialogDirector

	Copyright © 1996 by John Lindal. All rights reserved.

 ******************************************************************************/

#include <JXStdInc.h>
#include <JXNewDisplayDialog.h>
#include <JXWindow.h>
#include <JXTextButton.h>
#include <JXInputField.h>
#include <JXStaticText.h>
#include <jXGlobals.h>
#include <JString.h>
#include <jAssert.h>

/******************************************************************************
 Constructor

 ******************************************************************************/

JXNewDisplayDialog::JXNewDisplayDialog
	(
	JXWindowDirector* supervisor
	)
	:
	JXDialogDirector(supervisor, kJTrue)
{
	BuildWindow();
}

/******************************************************************************
 Destructor

 ******************************************************************************/

JXNewDisplayDialog::~JXNewDisplayDialog()
{
}

/******************************************************************************
 BuildWindow (protected)

 ******************************************************************************/

void
JXNewDisplayDialog::BuildWindow()
{
// begin JXLayout

    JXWindow* window = new JXWindow(this, JXWindow::ScaleLayout(310),JXWindow::ScaleLayout(110), "");
    assert( window != NULL );
    SetWindow(window);

    JXTextButton* okButton =
        new JXTextButton(JGetString("okButton::JXNewDisplayDialog::JXLayout"), window,
                    JXWidget::kFixedRight, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(199),JXWidget::ScaleLayout(79), JXWidget::ScaleLayoutSpan(199,62),JXWidget::ScaleLayoutSpan(79,22));
    assert( okButton != NULL );
    okButton->SetShortcuts(JGetString("okButton::JXNewDisplayDialog::shortcuts::JXLayout"));

    JXTextButton* cancelButton =
        new JXTextButton(JGetString("cancelButton::JXNewDisplayDialog::JXLayout"), window,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(60),JXWidget::ScaleLayout(80), JXWidget::ScaleLayoutSpan(60,60),JXWidget::ScaleLayoutSpan(80,20));
    assert( cancelButton != NULL );

    itsDisplayName =
        new JXInputField(window,
                    JXWidget::kHElastic, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(20),JXWidget::ScaleLayout(40), JXWidget::ScaleLayoutSpan(20,270),JXWidget::ScaleLayoutSpan(40,20));
    assert( itsDisplayName != NULL );

    JXStaticText* obj1_JXLayout =
        new JXStaticText(JGetString("obj1_JXLayout::JXNewDisplayDialog::JXLayout"), window,
                    JXWidget::kFixedLeft, JXWidget::kFixedTop,
                    JXWidget::ScaleLayout(20),JXWidget::ScaleLayout(20), JXWidget::ScaleLayoutSpan(20,110),JXWidget::ScaleLayoutSpan(20,20));
    assert( obj1_JXLayout != NULL );

// end JXLayout

	window->SetTitle("Open new display");
	SetButtons(okButton, cancelButton);

	itsDisplayName->SetIsRequired();
}

/******************************************************************************
 OKToDeactivate (virtual protected)

 ******************************************************************************/

JBoolean
JXNewDisplayDialog::OKToDeactivate()
{
	if (!JXDialogDirector::OKToDeactivate())
		{
		return kJFalse;
		}
	else if (Cancelled())
		{
		return kJTrue;
		}

	const JString displayName = itsDisplayName->GetText();
	JIndex displayIndex;
	if ((JXGetApplication())->OpenDisplay(displayName, &displayIndex))
		{
		itsDisplayIndex = displayIndex;
		return kJTrue;
		}
	else
		{
		return kJFalse;
		}
}
