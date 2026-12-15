#ifndef KEY_H
#define KEY_H

typedef enum {
    KEY_NONE = 0,
    KEY_1_PRESSED,
    KEY_2_PRESSED,
    KEY_4_PRESSED
} KeyEvent;

void Key_Init(void);
KeyEvent Key_Scan(void);

#endif
