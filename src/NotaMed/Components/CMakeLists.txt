qt_add_library(notamed_components STATIC)

qt_add_qml_module(notamed_components
    URI NotaMed.Components
    VERSION 1.0
    QML_FILES
        AmountField.qml
        AmountText.qml
        Avatar.qml
        Banner.qml
        BrandMark.qml
        Card.qml
        Chip.qml
        ClickShield.qml
        ConfirmDialog.qml
        CurrencyLabel.qml
        DateField.qml
        DatePickerPopup.qml
        EmptyState.qml
        FormField.qml
        HeroSurface.qml
        Icon.qml
        LinkButton.qml
        MasterDetailPage.qml
        ModalPopup.qml
        NavButton.qml
        NumberField.qml
        PasswordField.qml
        SearchField.qml
        SegmentedControl.qml
        StatCard.qml
        StatusBadge.qml
        StepIndicator.qml
        TextAreaField.qml
        TextInputField.qml
        ZelligeStar.qml
)

target_link_libraries(notamed_components PRIVATE Qt6::Quick Qt6::QuickControls2 notamed_theme notamed_style)
