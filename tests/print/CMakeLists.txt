# Lays documents out offscreen and reads the PDFs back.
cabinet_add_test(tst_page_layout SOURCES tst_page_layout.cpp LIBS cabinet_print Qt6::Pdf)
cabinet_add_test(tst_prescription SOURCES tst_prescription.cpp LIBS cabinet_print Qt6::Pdf)
