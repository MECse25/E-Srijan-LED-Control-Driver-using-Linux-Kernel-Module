# E-Srijan LED Control Driver — Linux Kernel Module

## Group Members

| Name               | SRN            |
|--------------------|----------------|
| Manas Patidar      | 251100610001   |
| Saumya Srivastava  | 251100610019   |
| Jinendra Jain      | 251100610027   |
| Athish Sabarish    | 251100610036   |

## Overview

A Linux kernel module that controls LEDs on the eSrijan DDK v2.1 board
via serial communication. The module exposes a `/proc` interface for
user-space commands and demonstrates five core kernel concepts:
`/proc` filesystem, workqueue, kernel timer, delays, and serial I/O.

## Hardware Platform

| Component       | Details                          |
|-----------------|----------------------------------|
| Board           | eSrijan DDK v2.1                 |
| Microcontroller | ATmega16/32                      |
| USB VID:PID     | 16C0:05DC                        |
| Serial Port     | /dev/ttyUSB0 (via USB-to-Serial) |
| Host System     | Ubuntu 24.04, Kernel 6.17        |

## Five Kernel Concepts Demonstrated

1. **/proc entry** — `proc_create` exposes `/proc/led_control` for read/write
2. **Kernel timer** — `mod_timer` fires every 5s to monitor LED state
3. **Work queue** — `queue_work` defers serial write out of interrupt context
4. **Delays** — `msleep(50)` settle delay before serial send
5. **Serial I/O** — `kernel_write` sends ON/OFF commands to `/dev/ttyUSB0`

## Build & Run

```bash
# Install dependencies
sudo apt install build-essential linux-headers-$(uname -r) -y

# Build
make clean && make

# Load
sudo insmod led_driver.ko
sudo dmesg | tail -5

# Control LEDs
echo ON  | sudo tee /proc/led_control
echo OFF | sudo tee /proc/led_control
cat /proc/led_control

# Watch kernel log
sudo dmesg | grep "led_ctrl" | tail -20

# Unload
sudo rmmod led_driver
```

## File Structure

| File           | Purpose                                      |
|----------------|----------------------------------------------|
| `led_driver.c` | Main kernel module — all five concepts       |
| `Makefile`     | Builds `led_driver.ko` against running kernel |
| `README.md`    | Project documentation                        |
