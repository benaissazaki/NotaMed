# Lays documents out offscreen and reads the PDFs back.
cabinet_add_test(tst_page_layout SOURCES tst_page_layout.cpp LIBS cabinet_print Qt6::Pdf)
set_tests_properties(tst_page_layout PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
cabinet_add_test(tst_prescription SOURCES tst_prescription.cpp LIBS cabinet_print Qt6::Pdf)
set_tests_properties(tst_prescription PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
