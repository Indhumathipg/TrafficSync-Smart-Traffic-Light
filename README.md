# TrafficSync – Smart Traffic Light Control System

## Project Overview

TrafficSync is an Arduino-based smart traffic management system designed to control traffic signals at a four-way intersection.

The system uses infrared (IR) sensors to detect vehicle presence and estimate traffic demand on four roads: North, East, South, and West.

Based on the detected traffic demand, the system dynamically adjusts green signal duration and prioritizes roads that have been waiting for multiple cycles.

## Features

- Four-direction traffic signal management.
- IR sensor-based vehicle detection.
- Adaptive green signal timing.
- Traffic demand estimation.
- Waiting-time-based road prioritization.
- Automatic traffic signal transitions.
- TM1637 digital countdown display.
- Serial Monitor debugging.

## Hardware Components

- Arduino board
- 8 IR obstacle sensors
- 2 × 74HC595 shift registers
- Red, Yellow and Green LEDs
- TM1637 4-digit display
- Connecting wires and breadboard

## Software Requirements

- Arduino IDE
- TM1637Display library
- Arduino-compatible board

## Traffic Signal Timing

| Traffic Demand | Green Duration |
|---|---:|
| No demand | 3 seconds |
| Low demand | 8 seconds |
| High demand | 15 seconds |

## Working Principle

1. IR sensors detect vehicles on all four roads.
2. The Arduino estimates traffic demand.
3. The system selects the road based on demand and waiting time.
4. The selected road receives a green signal.
5. The signal changes from green to yellow.
6. All roads briefly receive red signals before the next cycle.

## Project Purpose

The purpose of this project is to demonstrate adaptive traffic signal control using embedded systems, sensor technology, and C++ programming.

