CXX      ?= g++
CXXFLAGS ?= -std=c++14 -Wall -Wextra -pedantic -O2 -Iinclude

ifeq ($(OS),Windows_NT)
    EXE_EXT := .exe
    RM_CMD  := del /Q /F
else
    EXE_EXT :=
    RM_CMD  := rm -f
endif

APP_BIN  := attendance_manager$(EXE_EXT)
TEST_BIN := test_attendance$(EXE_EXT)

CORE_SRCS := \
    src/Date.cpp \
    src/Person.cpp \
    src/Student.cpp \
    src/Instructor.cpp \
    src/AttendancePolicy.cpp \
    src/Course.cpp \
    src/AttendanceRecord.cpp \
    src/ReportExporter.cpp \
    src/FileStorage.cpp \
    src/AttendanceManager.cpp \
    src/ConsoleUI.cpp

APP_SRCS  := $(CORE_SRCS) src/main.cpp
TEST_SRCS := $(CORE_SRCS) tests/test_attendance.cpp

.PHONY: all run demo test clean

all: $(APP_BIN)

$(APP_BIN): $(APP_SRCS)
	$(CXX) $(CXXFLAGS) $(APP_SRCS) -o $(APP_BIN)

$(TEST_BIN): $(TEST_SRCS)
	$(CXX) $(CXXFLAGS) $(TEST_SRCS) -o $(TEST_BIN)

run: $(APP_BIN)
	./$(APP_BIN)

demo: $(APP_BIN)
	./$(APP_BIN) --demo

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	-$(RM_CMD) $(APP_BIN) $(TEST_BIN)
