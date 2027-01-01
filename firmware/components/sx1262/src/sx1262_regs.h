#pragma once

/*
 * Command opcodes and register addresses for the SX1262.
 *
 * Section and table numbers refer to the Semtech SX1261/2 datasheet,
 * DS.SX1261-2.W.APP Rev. 1.2:
 * https://cdn.sparkfun.com/assets/6/b/5/1/4/SX1262_datasheet.pdf
 */

/* Register access commands (table 11-2) */
#define SX1262_CMD_WRITE_REGISTER 0x0D /* Section 13.2.1 */
#define SX1262_CMD_READ_REGISTER  0x1D /* Section 13.2.2 */
