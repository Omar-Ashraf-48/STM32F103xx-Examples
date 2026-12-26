#!/bin/bash
openocd -f bluepill.cfg -c "program firmware.elf verify reset exit"
