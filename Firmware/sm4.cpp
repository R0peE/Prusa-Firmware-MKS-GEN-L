//sm4.cpp - simple 4-axis stepper control
#include "sm4.h"
#include <avr/io.h>
#include <avr/pgmspace.h>
#include <math.h>
#include "Arduino.h"
#include "planner.h"

#include "boards.h"
#define false 0
#define true 1
#include "Configuration_var.h"


#ifdef NEW_XYZCAL


// Signal pinouts

// direction signal - MiniRambo
//#define X_DIR_PIN    48 //PL1 (-)
//#define Y_DIR_PIN    49 //PL0 (-)
//#define Z_DIR_PIN    47 //PL2 (-)
//#define E0_DIR_PIN   43 //PL6 (+)

//direction signal - EinsyRambo
//#define X_DIR_PIN    49 //PL0 (+)
//#define Y_DIR_PIN    48 //PL1 (-)
//#define Z_DIR_PIN    47 //PL2 (+)
//#define E0_DIR_PIN   43 //PL6 (-)

//step signal pinout - common for all rambo boards
//#define X_STEP_PIN   37 //PC0 (+)
//#define Y_STEP_PIN   36 //PC1 (+)
//#define Z_STEP_PIN   35 //PC2 (+)
//#define E0_STEP_PIN  34 //PC3 (+)

// MKS GEN L 2.0
// X_DIR_PIN 		A1 - PF1
// Y_DIR_PIN 		A7 - PF7
// Z_DIR_PIN 		D48 - PL1
// E0_DIR_PIN 		D28 - PA6
// E1_DIR_PIN 		D34 - PC3

// X_STEP_PIN 		A0 - PF0
// Y_STEP_PIN 		A6 - PF6
// Z_STEP_PIN 		D46 - PL3
// E0_STEP_PIN 		D26 - PA4
// E1_STEP_PIN 		D36 - PC1

// FYSETC F6
// Same as MKS GEN L except Z axis
// Z_DIR_PIN            D48 - PL1
// Z_STEP_PIN           D43 - PL6

#define XDIR INVERT_X_DIR:!INVERT_X_DIR
#define YDIR INVERT_Y_DIR:!INVERT_Y_DIR
#define ZDIR INVERT_Z_DIR:!INVERT_Z_DIR
#define EDIR INVERT_E0_DIR:!INVERT_E0_DIR

uint8_t dir_mask = 0x0F^(INVERT_X_DIR | (INVERT_Y_DIR << 1) | (INVERT_Z_DIR << 2) | (INVERT_E0_DIR << 3));

sm4_stop_cb_t sm4_stop_cb = 0;

sm4_update_pos_cb_t sm4_update_pos_cb = 0;

sm4_calc_delay_cb_t sm4_calc_delay_cb = 0;

void sm4_set_dir(uint8_t axis, uint8_t dir)
{
	switch (axis)
	{
#if ((MOTHERBOARD == BOARD_RAMBO_MINI_1_0) || (MOTHERBOARD == BOARD_RAMBO_MINI_1_3))
	case 0: if (dir == INVERT_X_DIR) PORTL |= 2; else PORTL &= ~2; break;
	case 1: if (dir == INVERT_Y_DIR) PORTL |= 1; else PORTL &= ~1; break;
	case 2: if (dir == INVERT_Z_DIR) PORTL |= 4; else PORTL &= ~4; break;
	case 3: if (dir == INVERT_E0_DIR) PORTL |= 64; else PORTL &= ~64; break;
#elif ((MOTHERBOARD == BOARD_EINSY_1_0a))
	case 0: if (dir == INVERT_X_DIR) PORTL |= 1; else PORTL &= ~1; break;
	case 1: if (dir == INVERT_Y_DIR) PORTL |= 2; else PORTL &= ~2; break;
	case 2: if (dir == INVERT_Z_DIR) PORTL |= 4; else PORTL &= ~4; break;
	case 3: if (dir == INVERT_E0_DIR) PORTL |= 64; else PORTL &= ~64; break;
/*MKS*/
#elif (MOTHERBOARD == BOARD_MKS_GEN_L) || (MOTHERBOARD == BOARD_FYSETC_F6)
	case 0: if (dir == INVERT_X_DIR) PORTF |= 2; else PORTF &= ~2; break;
	case 1: if (dir == INVERT_Y_DIR) PORTF |= 128; else PORTF &= ~128; break;
	case 2: if (dir == INVERT_Z_DIR) PORTL |= 2; else PORTL &= ~2; break;
	case 3: if (dir == INVERT_E0_DIR) PORTA |= 64; else PORTA &= ~64; break;
#endif /*MKS*/
	}
	asm("nop");
}

void sm4_set_dir_bits(uint8_t dir_bits)
{
/*MKS*/
#if ((MOTHERBOARD == BOARD_RAMBO_MINI_1_0) || (MOTHERBOARD == BOARD_RAMBO_MINI_1_3) || (MOTHERBOARD == BOARD_EINSY_1_0a))
	uint8_t portL = PORTL;
	portL &= 0xb8; //set direction bits to zero
	//TODO -optimize in asm
#endif
/*MKS*/
#if ((MOTHERBOARD == BOARD_RAMBO_MINI_1_0) || (MOTHERBOARD == BOARD_RAMBO_MINI_1_3))
	dir_bits ^= dir_mask;
	if (dir_bits & 1) portL |= 2;  //set X direction bit
	if (dir_bits & 2) portL |= 1;  //set Y direction bit
	if (dir_bits & 4) portL |= 4;  //set Z direction bit
	if (dir_bits & 8) portL |= 64; //set E direction bit
#elif ((MOTHERBOARD == BOARD_EINSY_1_0a))
	dir_bits ^= dir_mask;
	if (dir_bits & 1) portL |= 1;  //set X direction bit
	if (dir_bits & 2) portL |= 2;  //set Y direction bit
	if (dir_bits & 4) portL |= 4;  //set Z direction bit
	if (dir_bits & 8) portL |= 64; //set E direction bit
/*MKS*/
#elif (MOTHERBOARD == BOARD_MKS_GEN_L) || (MOTHERBOARD == BOARD_FYSETC_F6)
    register uint8_t portF = PORTF & (~(0x80 | 0x02));
	dir_bits ^= dir_mask;
	if (dir_bits & 1) portF |= 2;                     //set X direction bit
	if (dir_bits & 2) portF |= 128;                   //set Y direction bit
	if (dir_bits & 4) PORTL |= 2; else PORTL &= ~2;   //set Z direction bit
	if (dir_bits & 8) PORTA |= 64; else PORTA &= ~64; //set E direction bit
	PORTF = portF;
/*MKS*/
#endif
/*MKS*/
	//PORTL = portL;
/*MKS*/
	asm("nop");
}

void sm4_do_step(uint8_t axes_mask)
{
#if ((MOTHERBOARD == BOARD_RAMBO_MINI_1_0) || (MOTHERBOARD == BOARD_RAMBO_MINI_1_3) || (MOTHERBOARD == BOARD_EINSY_1_0a))
#ifdef TMC2130_DEDGE_STEPPING
	PINC = (axes_mask & 0x0f); // toggle step signals by mask
#else
	uint8_t portC = PORTC & 0xf0;
	PORTC = portC | (axes_mask & 0x0f); //set step signals by mask
	asm("nop");
	PORTC = portC; //set step signals to zero
	asm("nop");
#endif
/*MKS*/
#elif (MOTHERBOARD == BOARD_MKS_GEN_L) || (MOTHERBOARD == BOARD_FYSETC_F6)
#ifdef TMC2130_DEDGE_STEPPING
	register uint8_t maskF = 0;
	register uint8_t maskL = 0;
	register uint8_t maskA = 0;
	if (axes_mask & 1) maskF |= 1;
	if (axes_mask & 2) maskF |= 0x40;
	if (axes_mask & 4) maskL = 0x08;
	if (axes_mask & 8) maskA = 0x10;
	PINF = maskF;
	PINL = maskL;
	PINA = maskA;
#else
	register uint8_t portF = PORTF & (~(0x40 | 0x01));
	register uint8_t portL = 
        #if MOTHERBOARD == BOARD_FYSETC_F6
	    PORTL & (~0x40);
        #else
	    PORTL & (~0x08);
        #endif
	register uint8_t portA = PORTA & (~0x10);
	if (axes_mask & 1) portF |= 1;
	if (axes_mask & 2) portF |= 0x40;
	if (axes_mask & 4)
        #if MOTHERBOARD == BOARD_FYSETC_F6
	    portL |= 0x40;
	#else
	    portL |= 0x08;
	#endif
	if (axes_mask & 8) portA |= 0x10;
	PORTF = portF;
	PORTL = portL;
	PORTA = portA;
	PORTF = portF & (~(0x40 | 0x01));
	PORTL = 
        #if MOTHERBOARD == BOARD_FYSETC_F6
	    portL & (~0x40);
	#else
	    portL & (~0x08);
	#endif
	PORTA = portA & (~0x10);
#endif // TMC2130_DEDGE_STEPPING
/*MKS*/
#endif //((MOTHERBOARD == BOARD_RAMBO_MINI_1_0) || (MOTHERBOARD == BOARD_RAMBO_MINI_1_3) || (MOTHERBOARD == BOARD_EINSY_1_0a))
}

uint16_t sm4_line_xyz_ui(uint16_t dx, uint16_t dy, uint16_t dz){
	uint16_t dd = (uint16_t)(sqrt((float)(((uint32_t)dx)*dx + ((uint32_t)dy*dy) + ((uint32_t)dz*dz))) + 0.5);
	uint16_t nd = dd;
	uint16_t cx = dd;
	uint16_t cy = dd;
	uint16_t cz = dd;
	uint16_t x = 0;
	uint16_t y = 0;
	uint16_t z = 0;
	while (nd){
        if (planner_aborted) break;
		if (sm4_stop_cb && (*sm4_stop_cb)()) break;
		uint8_t sm = 0; //step mask
		if (cx <= dx){
			sm |= 1;
			cx += dd;
			x++;
		}
		if (cy <= dy){
			sm |= 2;
			cy += dd;
			y++;
		}
		if (cz <= dz){
			sm |= 4;
			cz += dd;
			z++;
		}
		cx -= dx;
		cy -= dy;
		cz -= dz;
		sm4_do_step(sm);
		uint16_t delay = SM4_DEFDELAY;
		if (sm4_calc_delay_cb) delay = (*sm4_calc_delay_cb)(nd, dd);
		if (delay) delayMicroseconds(delay);
		nd--;
	}
	if (sm4_update_pos_cb)
		(*sm4_update_pos_cb)(x, y, z, 0);
	return nd;
}

#endif //NEW_XYZCAL
