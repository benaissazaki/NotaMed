# The printed guides (French, A4). Needs typst.
all: guide-medecin.pdf guide-technique.pdf

%.pdf: %.typ style.typ $(wildcard images/*.png)
	typst compile --ignore-system-fonts --font-path ../../resources/fonts $< $@
