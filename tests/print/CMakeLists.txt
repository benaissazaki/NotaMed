# Lays documents out offscreen and reads the PDFs back.
notamed_add_test(tst_page_layout SOURCES tst_page_layout.cpp LIBS notamed_print Qt6::Pdf)
notamed_add_test(tst_prescription SOURCES tst_prescription.cpp LIBS notamed_print Qt6::Pdf)
