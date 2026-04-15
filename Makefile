.PHONY: all sprint1 sprint2 clean

CC ?= gcc
CFLAGS_COMMON := -O3 -march=native -std=c11 -Wall -Wextra -Wshadow -Wstrict-prototypes \
	-fno-omit-frame-pointer -fopenmp
LDFLAGS_COMMON := -fopenmp
LDLIBS_COMMON := -lm

SPRINT1_SRC := \
	sprints/sprint1/prototypes/main.c \
	sprints/sprint1/prototypes/timeutil.c \
	sprints/sprint1/prototypes/cpu_affinity.c \
	sprints/sprint1/prototypes/csv_out.c \
	sprints/sprint1/prototypes/kernels.c

SPRINT2_SRC := \
	sprints/sprint2/src/main.c \
	sprints/sprint2/src/engine.c \
	sprints/sprint2/src/json_writer.c \
	sprints/sprint2/src/host_info.c \
	sprints/sprint2/src/timeutil.c \
	sprints/sprint2/src/cpu_affinity.c \
	sprints/sprint2/src/stats.c \
	sprints/sprint2/src/compute_bmm.c \
	sprints/sprint2/src/memory_stream.c

all: sprint1

sprint1: build/sprint1/bench_sprint1

build/sprint1/bench_sprint1: $(SPRINT1_SRC) sprints/sprint1/prototypes/bench.h
	@mkdir -p build/sprint1
	$(CC) $(CFLAGS_COMMON) $(SPRINT1_SRC) -o $@ $(LDFLAGS_COMMON) $(LDLIBS_COMMON)

sprint2: build/sprint2/portaPerf_v0

build/sprint2/portaPerf_v0: $(SPRINT2_SRC) sprints/sprint2/src/engine.h sprints/sprint2/src/json_writer.h sprints/sprint2/src/host_info.h sprints/sprint2/src/timeutil.h sprints/sprint2/src/cpu_affinity.h sprints/sprint2/src/stats.h sprints/sprint2/src/compute_bmm.h sprints/sprint2/src/memory_stream.h
	@mkdir -p build/sprint2
	$(CC) $(CFLAGS_COMMON) $(SPRINT2_SRC) -o $@ $(LDFLAGS_COMMON) $(LDLIBS_COMMON)

clean:
	rm -rf build
