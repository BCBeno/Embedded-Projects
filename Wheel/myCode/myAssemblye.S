#define __SFR_OFFSET 0
#include "avr/io.h"

.global cycle
.global configure

configure:
    ldi r16, 0x5F
    out SPL, r16
    ldi r16, 0x02
    out SPH, r16 

    sbi DDRB,0          ; Set PB0 as output 
    sbi DDRB,1          ; Set PB1 as output 
    sbi DDRB,5          ; Set PB5 as output (LED) 

    cbi DDRB,4          ; Set PB4 as input 
    cbi DDRD,7          ; Set PD7 as input 

    sbi PORTB,4         ; Enable pull-up resistor on PB4
    sbi PORTD,7         ; Enable pull-up resistor on PD7

    sbi PORTB,0         ; Left Control Off
    sbi PORTB,1         ; Right Control Off
    cbi PORTB,5         ; Led Off

cycle:
    sbis PINB,4         ; Skip next instruction if PB4 is not pressed
    rcall right         ; Call 'right' routine if PB4 is pressed

    sbis PIND,7         ; Skip next instruction if PD7 not pressed
    rcall left          ; Call 'left' routine if PD7 is pressed
    rjmp cycle          ; Loop

right:
    sbi PORTB,0         ; Disable left control
    cbi PORTB,1         ; Enable right control
    rcall delay         ; Add delay to allow movement
    sbi PORTB,5         ; Led on
    ret

left:
    cbi PORTB,0         ; Enable left control
    sbi PORTB,1         ; Disable right control
    rcall delay         ; Add delay to allow movement
    cbi PORTB,5         ; Led off  
    ret

delay:
    ldi r18, 250
delay_outer:
    ldi r19, 250
delay_inner:
    dec r19
    brne delay_inner
    dec r18
    brne delay_outer
    ret


