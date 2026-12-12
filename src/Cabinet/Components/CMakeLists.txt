qt_add_library(cabinet_components STATIC)

qt_add_qml_module(cabinet_components
    URI Cabinet.Components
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
        SearchField.qml
        SegmentedControl.qml
        StatCard.qml
        StatusBadge.qml
        StepIndicator.qml
        TextAreaField.qml
        TextInputField.qml
        ZelligeStar.qml
)

target_link_libraries(cabinet_components PRIVATE Qt6::Quick Qt6::QuickControls2 cabinet_theme cabinet_style)
