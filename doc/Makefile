VERSION := $(shell git describe)
DATE := $(shell date "+%d %b %Y")
OPTIONS = -s\
		  -V colorlinks=true -V linkcolor=blue -V urlcolor=blue -V toccolor=blue\
		  --highlight-style=tango --number-sections\
		  --lua-filter=fmt/color.lua --lua-filter=fmt/bgcolor.lua\
		  --syntax-definition=fmt/inertia.xml\
		  --syntax-definition=fmt/bnf.xml
HTMLOPTIONS = -H fmt/style.css --toc --toc-depth=6
TEXOPTIONS = -H fmt/style.tex --resource-path=figs\
			 -V geometry:left=1.5in -V geometry:right=1.5in -V geometry:top=1.25in -V geometry:bottom=1.25in
.PHONY: html
html: manual.md pngs
	cat manual.md | ./fmt/filter.sh HTML | pandoc --from=markdown ${OPTIONS} ${HTMLOPTIONS} -o build/out.html
.PHONY: pdf
pdf: manual.md pngs
	cat manual.md | ./fmt/filter.sh TEX | pandoc --from=markdown ${OPTIONS} ${TEXOPTIONS} -o build/out.pdf
.PHONY: tex
tex: manual.md pngs
	cat manual.md | ./fmt/filter.sh TEX | pandoc --from=markdown ${OPTIONS} ${TEXOPTIONS} -o build/out.tex

.PHONY: pngs
pngs: figs/*
	cp figs/*.png build
figs/screens.png: figs/screens.gv
	dot -Tpng figs/screens.gv -o figs/screens.png
.PHONY: clean
clean:
	rm build/* 2> /dev/null || true
