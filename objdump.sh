mkdir -p .dump
objdump -D build/bfppp.o > .dump/bfppp.cpp-decompiled
objdump -S build/bfppp.o > .dump/bfppp.cpp-source
objdump -t build/bfppp.o > .dump/bfppp.cpp-symbol
objdump -h build/bfppp.o > .dump/bfppp.cpp-header
objdump -r build/bfppp.o > .dump/bfppp.cpp-relocs
objdump -s build/bfppp.o > .dump/bfppp.cpp-contents
objdump -x build/bfppp.o > .dump/bfppp.cpp-allh