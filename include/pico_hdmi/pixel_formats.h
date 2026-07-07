/**
 * @file pixel_formats.h
 * @brief HSTX expand_tmds / expand_shift register constants for all PicoGPU pixel formats.
 *
 * Each pixel format requires two 32-bit HSTX register values:
 *   - expand_tmds  (hstx_ctrl_hw->expand_tmds)  — per-lane bit extraction and rotation
 *   - expand_shift (hstx_ctrl_hw->expand_shift)  — pixel packing: how many pixels fit per
 *                                                   32-bit DMA word and how far to shift
 *
 * These constants are passed to video_output_set_pixel_format() from display_rp2350.c
 * (GPU HAL layer) during SYSTEM_CONFIG (profile init) and SET_PIXEL_FORMAT commands.
 *
 * Values are grounded in:
 *   - The official RP2350 dvi_out_hstx_encoder.c example (Raspberry Pi)
 *   - pico_hdmi's existing RGB565 initialisation in video_output_core1_run() (verified working)
 *   - Spec §3.7 of the PicoGPU Master Specification v1.6
 *
 * Register field reference (hardware/structs/hstx_ctrl.h):
 *   expand_tmds fields (per lane, L0=blue, L1=green, L2=red):
 *     HSTX_CTRL_EXPAND_TMDS_Ln_NBITS_LSB  — number of bits to extract minus 1
 *     HSTX_CTRL_EXPAND_TMDS_Ln_ROT_LSB    — right-rotation amount before extraction
 *   expand_shift fields:
 *     HSTX_CTRL_EXPAND_SHIFT_ENC_N_SHIFTS_LSB — number of encoded (TMDS) pixels per word minus 1
 *     HSTX_CTRL_EXPAND_SHIFT_ENC_SHIFT_LSB    — bits to shift per TMDS pixel
 *     HSTX_CTRL_EXPAND_SHIFT_RAW_N_SHIFTS_LSB — number of raw (clock) pixels per word minus 1
 *     HSTX_CTRL_EXPAND_SHIFT_RAW_SHIFT_LSB    — bits to shift per raw pixel
 */

#ifndef PICO_HDMI_PIXEL_FORMATS_H
#define PICO_HDMI_PIXEL_FORMATS_H

#include "hardware/structs/hstx_ctrl.h"

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// 16bpp — RGB565 (2 bytes/pixel, 2 pixels per 32-bit DMA word)
// ============================================================================
// Layout in 32-bit word: [pixel1_16bit | pixel0_16bit]
//   Blue  (L0): bits [4:0]   → 5 bits, ROT=29 (right-rotate 29 = left-rotate 3)
//   Green (L1): bits [10:5]  → 6 bits, ROT=3  (left-rotate 3 past the blue bits)
//   Red   (L2): bits [15:11] → 5 bits, ROT=8  (right-rotate 8 = left-rotate 24)
//
// ENC_N_SHIFTS=2 (2 pixels), ENC_SHIFT=16 (shift 16 bits between pixels)
// These are the exact values used in pico_hdmi's video_output_core1_run() — confirmed working.

#define HSTX_EXPAND_TMDS_RGB565 \
    ((uint32_t)(4u << HSTX_CTRL_EXPAND_TMDS_L2_NBITS_LSB) | \
     (uint32_t)(8u << HSTX_CTRL_EXPAND_TMDS_L2_ROT_LSB)  | \
     (uint32_t)(5u << HSTX_CTRL_EXPAND_TMDS_L1_NBITS_LSB) | \
     (uint32_t)(3u << HSTX_CTRL_EXPAND_TMDS_L1_ROT_LSB)  | \
     (uint32_t)(4u << HSTX_CTRL_EXPAND_TMDS_L0_NBITS_LSB) | \
     (uint32_t)(29u << HSTX_CTRL_EXPAND_TMDS_L0_ROT_LSB))

#define HSTX_EXPAND_SHIFT_16BPP \
    ((uint32_t)(2u << HSTX_CTRL_EXPAND_SHIFT_ENC_N_SHIFTS_LSB) | \
     (uint32_t)(16u << HSTX_CTRL_EXPAND_SHIFT_ENC_SHIFT_LSB)   | \
     (uint32_t)(1u << HSTX_CTRL_EXPAND_SHIFT_RAW_N_SHIFTS_LSB) | \
     (uint32_t)(0u << HSTX_CTRL_EXPAND_SHIFT_RAW_SHIFT_LSB))

// ============================================================================
// 8bpp — RGB332 (1 byte/pixel, 4 pixels per 32-bit DMA word)
// ============================================================================
// Layout in 32-bit word: [pixel3_8bit | pixel2_8bit | pixel1_8bit | pixel0_8bit]
//   Pixel format: RRRGGGBB
//   Blue  (L0): bits [1:0] → 2 bits, ROT=26 (shift past 6 upper bits to align LSB pair)
//   Green (L1): bits [4:2] → 3 bits, ROT=29 (shift past 3 red bits; wraps around 32)
//   Red   (L2): bits [7:5] → 3 bits, ROT=0  (MSBs already at top of byte after ENC_SHIFT)
//
// ENC_N_SHIFTS=4 (4 pixels), ENC_SHIFT=8 (shift 8 bits between pixels)

#define HSTX_EXPAND_TMDS_RGB332 \
    ((uint32_t)(2u << HSTX_CTRL_EXPAND_TMDS_L2_NBITS_LSB) | \
     (uint32_t)(0u << HSTX_CTRL_EXPAND_TMDS_L2_ROT_LSB)  | \
     (uint32_t)(2u << HSTX_CTRL_EXPAND_TMDS_L1_NBITS_LSB) | \
     (uint32_t)(29u << HSTX_CTRL_EXPAND_TMDS_L1_ROT_LSB) | \
     (uint32_t)(1u << HSTX_CTRL_EXPAND_TMDS_L0_NBITS_LSB) | \
     (uint32_t)(26u << HSTX_CTRL_EXPAND_TMDS_L0_ROT_LSB))

#define HSTX_EXPAND_SHIFT_8BPP \
    ((uint32_t)(4u << HSTX_CTRL_EXPAND_SHIFT_ENC_N_SHIFTS_LSB) | \
     (uint32_t)(8u << HSTX_CTRL_EXPAND_SHIFT_ENC_SHIFT_LSB)    | \
     (uint32_t)(1u << HSTX_CTRL_EXPAND_SHIFT_RAW_N_SHIFTS_LSB) | \
     (uint32_t)(0u << HSTX_CTRL_EXPAND_SHIFT_RAW_SHIFT_LSB))

// ============================================================================
// 8bpp — MONO8 / greyscale (1 byte/pixel, 4 pixels per 32-bit DMA word)
// ============================================================================
// All three TMDS lanes extract the same 8 bits from the same position,
// replicating the grey value across R, G, B channels.
// Layout: [pixel3_8bit | pixel2_8bit | pixel1_8bit | pixel0_8bit]
//   All lanes: bits [7:0] → 8 bits, ROT=0
//
// ENC_N_SHIFTS=4, ENC_SHIFT=8 (same packing as RGB332)

#define HSTX_EXPAND_TMDS_MONO8 \
    ((uint32_t)(7u << HSTX_CTRL_EXPAND_TMDS_L2_NBITS_LSB) | \
     (uint32_t)(0u << HSTX_CTRL_EXPAND_TMDS_L2_ROT_LSB)  | \
     (uint32_t)(7u << HSTX_CTRL_EXPAND_TMDS_L1_NBITS_LSB) | \
     (uint32_t)(0u << HSTX_CTRL_EXPAND_TMDS_L1_ROT_LSB)  | \
     (uint32_t)(7u << HSTX_CTRL_EXPAND_TMDS_L0_NBITS_LSB) | \
     (uint32_t)(0u << HSTX_CTRL_EXPAND_TMDS_L0_ROT_LSB))

// HSTX_EXPAND_SHIFT_8BPP is reused for MONO8 (same packing)

// ============================================================================
// 24bpp — RGB888 (3 bytes/pixel packed, 1 pixel per 32-bit DMA word with 8 unused bits)
// ============================================================================
// Layout in 32-bit word: [0x00 | R_8bit | G_8bit | B_8bit]  (little-endian DMA)
//   Blue  (L0): bits [7:0]  → 8 bits, ROT=0
//   Green (L1): bits [15:8] → 8 bits, ROT=24 (rotate right 24 = rotate left 8, brings byte 1 to LSB)
//   Red   (L2): bits [23:16]→ 8 bits, ROT=16 (rotate right 16 brings byte 2 to LSB)
//
// ENC_N_SHIFTS=1 (1 pixel), ENC_SHIFT=32 (full word advance per pixel)
// NOTE: The framebuffer must store pixels as 0x00RRGGBB (padded to 4 bytes).

#define HSTX_EXPAND_TMDS_RGB888 \
    ((uint32_t)(7u << HSTX_CTRL_EXPAND_TMDS_L2_NBITS_LSB) | \
     (uint32_t)(16u << HSTX_CTRL_EXPAND_TMDS_L2_ROT_LSB) | \
     (uint32_t)(7u << HSTX_CTRL_EXPAND_TMDS_L1_NBITS_LSB) | \
     (uint32_t)(24u << HSTX_CTRL_EXPAND_TMDS_L1_ROT_LSB) | \
     (uint32_t)(7u << HSTX_CTRL_EXPAND_TMDS_L0_NBITS_LSB) | \
     (uint32_t)(0u << HSTX_CTRL_EXPAND_TMDS_L0_ROT_LSB))

#define HSTX_EXPAND_SHIFT_24BPP \
    ((uint32_t)(1u << HSTX_CTRL_EXPAND_SHIFT_ENC_N_SHIFTS_LSB) | \
     (uint32_t)(32u << HSTX_CTRL_EXPAND_SHIFT_ENC_SHIFT_LSB)   | \
     (uint32_t)(1u << HSTX_CTRL_EXPAND_SHIFT_RAW_N_SHIFTS_LSB) | \
     (uint32_t)(0u << HSTX_CTRL_EXPAND_SHIFT_RAW_SHIFT_LSB))

// ============================================================================
// 4bpp — RGB121 (4 bits/pixel, 8 pixels per 32-bit DMA word) [Illustrative]
// ============================================================================
// Layout in 32-bit word: [p7_4bit | p6_4bit | p5_4bit | p4_4bit | p3_4bit | p2_4bit | p1_4bit | p0_4bit]
// Pixel format: RGBB  (1-bit R, 2-bit G, 1-bit B)
//   Blue  (L0): bit  [0]    → 1 bit,  ROT=28
//   Green (L1): bits [2:1]  → 2 bits, ROT=30
//   Red   (L2): bit  [3]    → 1 bit,  ROT=1  (MSB of nibble)
//
// ENC_N_SHIFTS=8 (8 pixels), ENC_SHIFT=4 (shift 4 bits between pixels)

#define HSTX_EXPAND_TMDS_RGB121 \
    ((uint32_t)(0u << HSTX_CTRL_EXPAND_TMDS_L2_NBITS_LSB) | \
     (uint32_t)(1u << HSTX_CTRL_EXPAND_TMDS_L2_ROT_LSB)  | \
     (uint32_t)(1u << HSTX_CTRL_EXPAND_TMDS_L1_NBITS_LSB) | \
     (uint32_t)(30u << HSTX_CTRL_EXPAND_TMDS_L1_ROT_LSB) | \
     (uint32_t)(0u << HSTX_CTRL_EXPAND_TMDS_L0_NBITS_LSB) | \
     (uint32_t)(28u << HSTX_CTRL_EXPAND_TMDS_L0_ROT_LSB))

#define HSTX_EXPAND_SHIFT_4BPP \
    ((uint32_t)(8u << HSTX_CTRL_EXPAND_SHIFT_ENC_N_SHIFTS_LSB) | \
     (uint32_t)(4u << HSTX_CTRL_EXPAND_SHIFT_ENC_SHIFT_LSB)    | \
     (uint32_t)(1u << HSTX_CTRL_EXPAND_SHIFT_RAW_N_SHIFTS_LSB) | \
     (uint32_t)(0u << HSTX_CTRL_EXPAND_SHIFT_RAW_SHIFT_LSB))

// ============================================================================
// Convenience: bpp_class boot defaults (used by SYSTEM_CONFIG before SET_PIXEL_FORMAT)
// ============================================================================
// 8bpp  profiles → RGB332 by default
// 16bpp profiles → RGB565 by default
// 4bpp  profiles → RGB121 by default
// 24bpp profiles → RGB888 by default

#define HSTX_EXPAND_TMDS_DEFAULT_8BPP   HSTX_EXPAND_TMDS_RGB332
#define HSTX_EXPAND_TMDS_DEFAULT_16BPP  HSTX_EXPAND_TMDS_RGB565
#define HSTX_EXPAND_TMDS_DEFAULT_4BPP   HSTX_EXPAND_TMDS_RGB121
#define HSTX_EXPAND_TMDS_DEFAULT_24BPP  HSTX_EXPAND_TMDS_RGB888

#define HSTX_EXPAND_SHIFT_DEFAULT_8BPP   HSTX_EXPAND_SHIFT_8BPP
#define HSTX_EXPAND_SHIFT_DEFAULT_16BPP  HSTX_EXPAND_SHIFT_16BPP
#define HSTX_EXPAND_SHIFT_DEFAULT_4BPP   HSTX_EXPAND_SHIFT_4BPP
#define HSTX_EXPAND_SHIFT_DEFAULT_24BPP  HSTX_EXPAND_SHIFT_24BPP

#ifdef __cplusplus
}
#endif

#endif // PICO_HDMI_PIXEL_FORMATS_H
