# Lista de archivos del port, compartida por la consola y la prueba en PC
PORT_SRC := $(addprefix src/, \
  lol/matrix.cpp lol/timer.cpp ui/volumewindow.cpp \
  $(addsuffix .cpp,specache netcfg innet chat endgame loadgame profile cop statbar compiled \
    ant sensor demo lcache nfclient clisp gui transp collide property cache particle objects \
    extend console ability items dev chars level smallfnt automap help intsect loader2 seq \
    points fnt6x13 morpher menu director view configuration game light devsel crc gamma) \
  $(addprefix lisp/,lisp.cpp lisp_opt.cpp lisp_gc.cpp trig.cpp) \
  $(addprefix net/,gserver.cpp gclient.cpp fileman.cpp sock.cpp tcpip.cpp) \
  $(addprefix imlib/,$(addsuffix .cpp,filter image transimage linked input palette include \
    fonts specs supmorph pcxread jrand keys dprint status pmenu scroller filesel tools \
    guistat sprite jwindow video event)) \
  sdlport/timing.cpp sdlport/jdir.cpp \
  n3ds/video.cpp n3ds/event.cpp n3ds/hud.cpp n3ds/setup.cpp n3ds/sound.cpp)
PORT_INC := -I. -Isrc -Isrc/lisp -Isrc/imlib -Isrc/net -Isrc/n3ds
PORT_DEF := -DHAVE_CONFIG_H -DABUSE_N3DS -DNO_CHECK -DPACKAGE_NAME='"abuse"' -DPACKAGE_VERSION='"0.9-3ds"'
