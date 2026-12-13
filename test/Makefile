# Tests de la logica del firmware en el PC (sin placa).
#   make        -> compila y ejecuta
#   make FILTER=evolve  -> solo los tests cuyo nombre contenga "evolve"
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O1 -g -Wall -Wextra -Wno-unused-parameter \
            -fno-omit-frame-pointer
LDFLAGS  ?=
SRC_DIR  := ..
BUILD    := build
BIN      := $(BUILD)/tamapoke_tests

SOURCES := main.cpp shim/shim.cpp test_pet.cpp test_dex.cpp test_i18n.cpp test_blit.cpp test_batcurve.cpp test_power.cpp test_rest.cpp test_rotation.cpp \
           test_lazer.cpp test_shake.cpp test_steps.cpp test_sport.cpp test_gym.cpp test_battle_data.cpp test_battle.cpp test_backline.cpp test_side_btn.cpp test_battle_replay.cpp test_battle_vfx.cpp test_idle_trainer.cpp test_idle_trail.cpp test_idle.cpp test_outbreak.cpp test_team.cpp test_menu.cpp test_battle_gym.cpp test_fun.cpp test_wifipick.cpp test_weather.cpp test_holiday.cpp test_stackchan.cpp test_walltime.cpp test_skills.cpp test_battle_wx.cpp test_battle_status.cpp test_battle_bg.cpp test_xp.cpp test_moves.cpp test_moveid.cpp test_battle_ai.cpp test_moveset.cpp test_team_hint.cpp test_held.cpp test_berries.cpp test_rivals.cpp test_reward.cpp test_breed.cpp test_item_events.cpp test_recharge.cpp test_terrain.cpp test_phase.cpp test_bag.cpp test_farm_scene.cpp test_evo_scene.cpp test_collection.cpp test_field_items.cpp test_routeteam.cpp test_routes_cat.cpp test_energy.cpp test_movepick.cpp test_slice1.cpp test_recoil.cpp test_multihit.cpp test_selfstage.cpp test_drain.cpp test_f10i_var.cpp test_f10i_turn.cpp test_f10i_ctrl.cpp test_f10i_int.cpp test_vs_seeker.cpp test_progress.cpp test_farm_list.cpp test_framework_helpers.cpp $(SRC_DIR)/pet.cpp $(SRC_DIR)/i18n.cpp \
           $(SRC_DIR)/weather.cpp $(SRC_DIR)/holiday.cpp $(SRC_DIR)/stackchan.cpp $(SRC_DIR)/walltime.cpp

# ArduinoJson (solo cabeceras): la libreria que instala arduino-cli
ARDUINOJSON ?= $(firstword $(wildcard $(HOME)/Documents/Arduino/libraries/ArduinoJson/src \
                                      $(HOME)/Arduino/libraries/ArduinoJson/src))

.PHONY: all run clean asan
all: run

# las cabeceras del firmware tambien: dex.h es generado y sin ellas el binario
# de tests se quedaba viejo al regenerarlo
HEADERS := $(wildcard $(SRC_DIR)/*.h)

$(BIN): $(SOURCES) $(HEADERS) framework.h sim_player_moves.h shim/Arduino.h shim/Preferences.h
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -I shim -I $(ARDUINOJSON) -o $@ $(SOURCES) $(LDFLAGS)

run: $(BIN)
	@./$(BIN) $(FILTER)

# misma suite bajo AddressSanitizer + UBSan: caza desbordes e indices malos
asan: CXXFLAGS += -fsanitize=address,undefined -fno-sanitize-recover=all
asan: BIN := $(BUILD)/tamapoke_tests_asan
asan:
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -I shim -I $(ARDUINOJSON) -o $(BUILD)/tamapoke_tests_asan $(SOURCES) $(LDFLAGS)
	@./$(BUILD)/tamapoke_tests_asan $(FILTER)

clean:
	rm -rf $(BUILD)

# economia de una semana (docs/battle/LAZER.md): no es parte de `make`; `make econ`
.PHONY: econ sim_vs
econ:
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -I shim -I $(ARDUINOJSON) -o $(BUILD)/econ_week econ_week.cpp shim/shim.cpp $(SRC_DIR)/pet.cpp $(SRC_DIR)/i18n.cpp $(SRC_DIR)/weather.cpp $(SRC_DIR)/holiday.cpp $(SRC_DIR)/stackchan.cpp $(SRC_DIR)/walltime.cpp
	@./$(BUILD)/econ_week

# simulador de revanches por passos (F11-B): `make sim_vs`
sim_vs:
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -O2 -I shim -I $(ARDUINOJSON) -o $(BUILD)/sim_vs_seeker sim_vs_seeker.cpp shim/shim.cpp $(SRC_DIR)/pet.cpp $(SRC_DIR)/i18n.cpp $(SRC_DIR)/weather.cpp $(SRC_DIR)/holiday.cpp $(SRC_DIR)/stackchan.cpp $(SRC_DIR)/walltime.cpp
	@./$(BUILD)/sim_vs_seeker
