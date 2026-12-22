# Prueba en PC sin ventana: make -f host.mk
include port.mk
SRC := $(PORT_SRC) src/n3ds/platform_host.cpp
OBJ := $(SRC:%.cpp=build-host/%.o)
FL := -g -O1 -w -std=gnu++14 -fsigned-char -fsanitize=address,undefined -fno-omit-frame-pointer
abuse-host: $(OBJ)
	@g++ $(FL) $^ -o $@
build-host/%.o: %.cpp
	@mkdir -p $(@D)
	@g++ $(FL) $(PORT_INC) $(PORT_DEF) -MMD -c $< -o $@
-include $(OBJ:.o=.d)
