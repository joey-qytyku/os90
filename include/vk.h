/*  ATM and the OS/90 keyboard driver use these virtual keys.
    They are deliberately organized to be grouped and sorted for efficient
    translation of lookup tables and switch/case.

    ATM does not define the keyboard, the layout, its interface, or anything
    like that. It only defines virtual keys, and their physical mapping is
    implementation specific.

    VK is designed around the PC AT enhanced keyboard. */

#define VK_A 0U
#define VK_B 1U
#define VK_C 2U
#define VK_D 3U
#define VK_E 4U
#define VK_F 5U
#define VK_G 6U
#define VK_H 7U
#define VK_I 8U
#define VK_J 9U
#define VK_K 10U
#define VK_L 11U
#define VK_M 12U
#define VK_N 13U
#define VK_O 14U
#define VK_P 15U
#define VK_Q 16U
#define VK_R 17U
#define VK_S 18U
#define VK_T 19U
#define VK_U 20U
#define VK_V 21U
#define VK_W 22U
#define VK_X 23U
#define VK_Y 24U
#define VK_Z 25U

#define VK_0 26U
#define VK_1 27U
#define VK_2 28U
#define VK_3 29U
#define VK_4 30U
#define VK_5 31U
#define VK_6 32U
#define VK_7 33U
#define VK_8 34U
#define VK_9 35U

#define VK_F1  36U
#define VK_F2  37U
#define VK_F3  38U
#define VK_F4  39U
#define VK_F5  40U
#define VK_F6  41U
#define VK_F7  42U
#define VK_F8  43U
#define VK_F9  44U
#define VK_F10 45U
#define VK_F11 46U
#define VK_F12 47U

/**/
#define VK_PLUS  36U
#define VK_MINUS 37U

/* Modifier keys that do not have an ASCII representation on their own. */
#define VK_LSHIFT
#define VK_RSHIFT
#define VK_LALT
#define VK_RALT

#define VK_ENTER
#define VK_ESC
#define VK_TAB


#define VK_UP
#define VK_DOWN
#define VK_LEFT
#define VK_RIGHT
