
######################################################################################
##  								 SETTINGS                                       ##
######################################################################################

## path stuff
DOCS_PATH:=./doc
DEMO_PATH=example
SRC_PATH=src


## Documents settings
DOXYFILE:=.Doxyfile


## Demo settings
DEMO_LIST = $(shell find $(DEMO_PATH) -type f -name Makefile -printf "%h ")

######################################################################################
##  								 RECIPES                                        ##
######################################################################################


.PHONY: usage all docs nuke test clean demos $(DEMO_LIST)

usage:
	echo "make docs		to create documentation"
	echo "make nuke		to rebuild the single header neuklear.h from source"
	echo "make test		to test neuklear.h"
	echo "make demos	to build all of the demos"
	echo "make all 		to re-pack the header and create documentation"

all: docs nuke demos
demos: $(DEMO_LIST)


########################################################################################
##   Neuklear.h

nuke:
	python3 $(SRC_PATH)/build.py

test:
	@mkdir -p debug/bin
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_values.c -o debug/bin/test_values -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_memory.c -o debug/bin/test_memory -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_text.c -o debug/bin/test_text -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_undo.c -o debug/bin/test_undo -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_popup.c -o debug/bin/test_popup -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_layout.c -o debug/bin/test_layout -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_input.c -o debug/bin/test_input -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_keys.c -o debug/bin/test_keys -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_focus.c -o debug/bin/test_focus -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_focus_random.c -o debug/bin/test_focus_random -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_software.c -o debug/bin/test_software -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_fonts.c -o debug/bin/test_fonts -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_dock.c -o debug/bin/test_dock -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_style.c -o debug/bin/test_style -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_sheet.c -o debug/bin/test_sheet -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_modules.c -o debug/bin/test_modules -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_editors.c -o debug/bin/test_editors -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined debug/test_font.c -o debug/bin/test_font -lm
	$(CC) -g -O1 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined -DNK_INCLUDE_CYRILLIC debug/test_font.c -o debug/bin/test_font_cyrillic -lm
	debug/bin/test_values
	debug/bin/test_memory
	debug/bin/test_text
	debug/bin/test_undo
	debug/bin/test_popup
	debug/bin/test_layout
	debug/bin/test_input
	debug/bin/test_keys
	debug/bin/test_focus
	debug/bin/test_focus_random
	debug/bin/test_software
	debug/bin/test_fonts
	debug/bin/test_dock
	debug/bin/test_style
	debug/bin/test_sheet
	debug/bin/test_modules
	debug/bin/test_editors
	debug/bin/test_font
	debug/bin/test_font_cyrillic

########################################################################################
##   Docs

docs: $(DOCS_PATH)/html/index.html

$(DOCS_PATH)/html/index.html: $(DOCS_PATH)/doxygen-awesome-css/doxygen-awesome.css $(DOXYFILE)
	doxygen $(DOXYFILE)

$(DOXYFILE):
	doxygen -g $@

$(DOCS_PATH)/doxygen-awesome-css/doxygen-awesome.css:
	git clone https://github.com/jothepro/doxygen-awesome-css.git $(DOCS_PATH)/doxygen-awesome-css --branch v2.3.4



########################################################################################
##   Demos

$(DEMO_LIST):
	$(MAKE) -C $@



########################################################################################
##   Utility helpers

clean:
	rm -rf $(DOCS_PATH)/html debug/bin
