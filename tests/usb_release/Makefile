CC ?= cc
export ASAN_OPTIONS ?= detect_leaks=0
SRC := ../../switch2/third_party/usbdirect
CFLAGS := -std=gnu11 -O1 -g -Wall -Wextra -Wno-unused-parameter -fno-pie -no-pie -fsanitize=address,undefined -I../../switch2 -DNS2USB_BUFFER_MIB=4 -DNS2USB_RX_MIB=8 -DNS2USB_COALESCE_MIB=8
SOURCES := $(addprefix $(SRC)/,mtp.c objdb.c dataset.c mtp_status.c upload_pipeline.c verify_sidecar.c) host_transport.c host_main.c
.PHONY: test
build/host_mtp: $(SOURCES) $(wildcard $(SRC)/*.h)
	mkdir -p build
	$(CC) $(CFLAGS) $(SOURCES) -lpthread -lcrypto -o $@
test: build/host_mtp
	python3 mtp_test.py build/host_mtp 512
	python3 mtp_test.py build/host_mtp 1024
	python3 test_cancel_retry.py build/host_mtp 1024
	python3 test_switch_cancel.py build/host_mtp 1024
	python3 test_verified_copy.py build/host_mtp 1024
	python3 test_gate.py build/host_mtp 1024
	python3 test_eject.py build/host_mtp 512
	python3 test_eject.py build/host_mtp 1024
	$(CC) $(CFLAGS) -I$(SRC) eta_status_test.c $(SRC)/mtp_status.c -lpthread -o build/eta_status
	build/eta_status

FAULT_WRAP = -Wl,--wrap=open -Wl,--wrap=write -Wl,--wrap=fsync -Wl,--wrap=close -Wl,--wrap=stat -Wl,--wrap=rename -Wl,--wrap=statvfs
build/host_faults: $(SOURCES) host_faults.c $(wildcard $(SRC)/*.h)
	mkdir -p build
	$(CC) $(CFLAGS) -I$(SRC) $(SOURCES) host_faults.c $(FAULT_WRAP) -lpthread -lcrypto -o $@
build/host_faults_async: $(SOURCES) host_faults.c $(wildcard $(SRC)/*.h)
	mkdir -p build
	$(CC) $(filter-out -DNS2USB_COALESCE_MIB=8,$(CFLAGS)) -DNS2USB_ASYNC_WRITER=1 -I$(SRC) $(SOURCES) host_faults.c $(FAULT_WRAP) -lpthread -lcrypto -o $@
.PHONY: integrity
integrity: build/host_faults build/host_faults_async
	python3 test_integrity.py build/host_faults 1024
	python3 test_integrity.py build/host_faults_async 1024
	LAB_MODE="Upload mode: queued 4 x 8 MiB" python3 test_cancel_retry.py build/host_faults_async 1024
	python3 test_switch_cancel.py build/host_faults_async 1024

build/host_scale: $(SOURCES) scale_sparse.c $(wildcard $(SRC)/*.h)
	mkdir -p build
	$(CC) $(CFLAGS) -I$(SRC) $(SOURCES) scale_sparse.c -Wl,--wrap=open,--wrap=write,--wrap=close,--wrap=fsync,--wrap=statvfs -lpthread -lcrypto -o $@
.PHONY: scale
scale: build/host_scale
	python3 test_scale_cloud.py build/host_scale 1024
