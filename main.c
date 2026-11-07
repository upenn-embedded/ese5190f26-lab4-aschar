/*
 * ESE519_Lab4_Pong_Starter.c
 * Part E
 * Level 1 - Physical Pause Button
 * Level 2 - Choose difficulty level with ESP32
 * Level 3 - Photoresistor Dark mode
 */ 

#define F_CPU 16000000UL

#include <avr/io.h>
#include "lib\ST7735.h"
#include "lib\LCD_GFX.h"
#include <util/delay.h>

// Configuration constants
#define WINNING_SCORE 5    // Target score
#define PADDLE_WIDTH 4
#define PADDLE_HEIGHT 20
#define PADDLE_EDGE 2      // Distance from screen edge
#define BALL_SIZE 3
#define JOYSTICK_UP 300
#define JOYSTICK_DOWN 700

static int16_t ball_x, ball_y;      // Ball position
static int16_t ball_dx, ball_dy;    // Ball velocity

static int16_t player_x, player_y;  // Player paddle
static int16_t player_score;        // Player score

static int16_t computer_x, computer_y;  // Computer paddle
static int16_t computer_score;       // Computer score

// Photoresistor mode
#define LDR_CHANNEL 1
#define LDR_DARK_BELOW 550      // Dark below this
#define LDR_LIGHT_ABOVE 700     // Light above this
#define THEME_CHECK_FRAMES 10

static uint16_t bg_color = WHITE;
static uint16_t fg_color = BLACK;
static uint8_t dark_mode = 0;

// Configure ADC, GPIO Pins, Buzzer, DC Motor
void peripheral_init(void) {
    // LED pins PD1 Player, PD2 Computer
    DDRD |= (1 << DDD1) | (1 << DDD2);
    PORTD &= ~((1 << PORTD1) | (1 << PORTD2));
    
    DDRD |= (1 << DDD5);    // PD5 buzzer

    // LCD backlight setup
    DDRD |= (1 << DDD6);
    PORTD |= (1 << PORTD6);

    // ADC setup
    PRR0 &= ~(1 << PRADC);
    ADMUX |= (1 << REFS0);  // Vref = AVCC
    ADMUX &= ~(1 << REFS1);
    ADCSRA |= (1 << ADPS0) | (1 << ADPS1) | (1 << ADPS2); // 128 prescaler
    ADMUX &= ~((1 << MUX0) | (1 << MUX1) | (1 << MUX2) | (1 << MUX3));
    DIDR0 |= (1 << ADC0D) | (1 << ADC1D);
    ADCSRA |= (1 << ADEN);

    // Timer 2 DC motor PD3 (Fast PWM Mode 3)
    DDRD |= (1 << DDD3);
    TCCR2A = (1 << COM2B1) | (1 << WGM21) | (1 << WGM20);
    TCCR2B = (1 << CS21) | (1 << CS20); // 256 prescaler
    OCR2B = 0;      // Initial motor speed = 0

    // ESP32 up down
    DDRC &= ~((1 << DDC4) | (1 << DDC5));
    PORTC &= ~((1 << PORTC4) | (1 << PORTC5));

    // ESP32 difficulty
    DDRC &= ~(1 << DDC2);
    PORTC |= (1 << PORTC2);

    // Physical pause button PC3
    DDRC &= ~(1 << DDC3);
    PORTC |= (1 << PORTC3);

    // Photoresistor on PC1 (input, no pull-up)
    DDRC &= ~(1 << DDC1);
    PORTC &= ~(1 << PORTC1);
}

// Read analog channel from ADC
uint16_t readADC(uint8_t channel) {
    ADMUX = (ADMUX & 0xF0) | (channel & 0x0F);
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
    return ADC;     // 0-1023
}

// 2.5KHz Buzzer tone for specific duration (ms)
void buzzer_tone(uint16_t duration) {
    // 2.5 KHz = 400ms
    // cycles = duration/ 400ms = duration * 2.5
    uint32_t cycles = ((uint32_t)duration * 25) / 10;
    
    // Software bit-banging PD5 Timer1 OCR1B
    while (cycles--) {
        PORTD |= (1 << PORTD5);    //High
        _delay_us(200);
        PORTD &= ~(1 << PORTD5);    //Low
        _delay_us(200);
    }
}

// Flash LED when scored
void flash_led(uint8_t player) {
    if (player == 1) {
        PORTD |= (1 << PD1);    // Player LED ON
        _delay_ms(100);         
        PORTD &= ~(1 << PD1);   // LED OFF
    }
    else if (player == 2){
        PORTD |= (1 << PD2);    // Computer LED ON
        _delay_ms(100);
        PORTD &= ~(1 << PD2);   // LED OFF
    }
}

// Ramp DC motor spin celebration flag
void motor_spin(void) {

    // Gradually increase motor speed
    for (int16_t speed = 0; speed <= 255; speed += 5) {
        OCR2B = (uint8_t)speed;
        _delay_ms(10);
    }

    // Gradual decrease motor speed
    for (int16_t speed = 255; speed >= 0; speed -= 5) {
        OCR2B = (uint8_t)speed;
        _delay_ms(10);
    }
    
    OCR2B = 0;
}

// Reset ball position and velocity
void reset_ball(void) {
    LCD_drawCircle(ball_x, ball_y, BALL_SIZE, bg_color);    // Erase ball
    
    // Reset to center
    ball_x = LCD_WIDTH / 2;
    ball_y = LCD_HEIGHT / 2;

    // Random ADC noise
    uint16_t direction = readADC(0);
    int16_t speedX = 1 + (direction % 3);   // 1 to 3 pixels per frame
    int16_t speedY = 1 + ((direction >> 2) % 3);
    
    ball_dx = (direction & 0x01) ? speedX : -speedX;    // Left vs Right
    ball_dy = ((direction >> 1) & 0x01) ? speedY : -speedY; // Up vs Down
}

// Scoreboard display
void display_score(void) {
    char score[4];

    // Player score into string
    score[0] = '0' + player_score;
    score[1] = ':';
    score[2] = '0' + computer_score;
    score[3] = '\0';
    LCD_drawString((LCD_WIDTH / 2) - 9, 4, score, fg_color, bg_color);
}

// Redraw screen when theme changes
void redraw_screen(void) {
    LCD_setScreen(bg_color);
    LCD_drawBlock(player_x, player_y, player_x + PADDLE_WIDTH, player_y + PADDLE_HEIGHT, MAGENTA);
    LCD_drawBlock(computer_x, computer_y, computer_x + PADDLE_WIDTH, computer_y + PADDLE_HEIGHT, GREEN);
    display_score();
}

// Read photoresistor and update theme
uint8_t update_theme(void) {
    uint16_t light = readADC(LDR_CHANNEL);

    if (!dark_mode && light < LDR_DARK_BELOW) {
        dark_mode = 1; bg_color = BLACK; fg_color = WHITE;
        return 1;
    }
    if (dark_mode && light > LDR_LIGHT_ABOVE) {
        dark_mode = 0; bg_color = WHITE; fg_color = BLACK;
        return 1;
    }
    return 0;
}

// Initialize game
void game_init(void) {
    update_theme();
    LCD_setScreen(bg_color);   // Clear screen

    // Player paddle
    player_x = PADDLE_EDGE;
    player_y = (LCD_HEIGHT - PADDLE_HEIGHT) / 2;
    LCD_drawBlock(player_x, player_y, player_x + PADDLE_WIDTH, player_y + PADDLE_HEIGHT, MAGENTA);

    // Computer paddle
    computer_x = LCD_WIDTH - PADDLE_WIDTH - PADDLE_EDGE;
    computer_y = (LCD_HEIGHT - PADDLE_HEIGHT) / 2;
    LCD_drawBlock(computer_x, computer_y, computer_x + PADDLE_WIDTH, computer_y + PADDLE_HEIGHT, GREEN);

    player_score = 0;
    computer_score = 0;
    
    reset_ball();
    display_score();
}

// Read joystick/ ESP32 and update paddles
void update_paddles(void) {
    uint16_t joystick = readADC(0);
    int16_t old_player_y = player_y;

    // Reading ESP32 from level shifter - 1(HIGH), 0(LOW)
    uint8_t esp32_up = (PINC & (1 << PC4)) ? 1 : 0;
    uint8_t esp32_down = (PINC & (1 << PC5)) ? 1 : 0;
    
    // Update player position
    if ((joystick < JOYSTICK_UP) || esp32_up) {
        if (player_y > 0) player_y -= 2;
    }
    else if ((joystick > JOYSTICK_DOWN) || esp32_down) {
        if (player_y < LCD_HEIGHT - PADDLE_HEIGHT) player_y += 2;
    }

    // Erase old paddle if Player moved
    if (player_y != old_player_y){
        LCD_drawBlock(player_x, old_player_y, player_x + PADDLE_WIDTH, old_player_y + PADDLE_HEIGHT, bg_color);
        LCD_drawBlock(player_x, player_y, player_x + PADDLE_WIDTH, player_y + PADDLE_HEIGHT, MAGENTA);
    }

    // Paddle tracking for Computer
    int16_t old_computer_y = computer_y;
    int16_t paddle_center = computer_y + PADDLE_HEIGHT / 2;

    if (ball_dx > 0) {
        if (paddle_center < ball_y && computer_y < LCD_HEIGHT - PADDLE_HEIGHT) {
            computer_y += 1;     // Move down toward ball
        }
        else if (paddle_center > ball_y && computer_y > 0) {
            computer_y -= 1;     // Move up toward ball
        }
    }

    // Erase old paddle if Computer moved
    if (computer_y != old_computer_y){
        LCD_drawBlock(computer_x, old_computer_y, computer_x + PADDLE_WIDTH, old_computer_y + PADDLE_HEIGHT, bg_color);
        LCD_drawBlock(computer_x, computer_y, computer_x + PADDLE_WIDTH, computer_y + PADDLE_HEIGHT, GREEN);
    }
}

// Update ball position
void update_ball(void) {
    LCD_drawCircle(ball_x, ball_y, BALL_SIZE, bg_color);    // Erase ball

    // ESP32 difficulty slider (1x = Easy(0), 2x = Hard(1))
    uint8_t difficulty_mode = (PINC & (1 << PINC2)) ? 1 : 0;
    int16_t speed_multiplier = difficulty_mode ? 2 : 1;

    ball_x += ball_dx * speed_multiplier;
    ball_y += ball_dy * speed_multiplier;

    // Bounce off Top/ Bottom walls
    if (ball_y - BALL_SIZE <= 0 || ball_y + BALL_SIZE >= LCD_HEIGHT) {
        ball_dy = -ball_dy;    // Reverse direction
        buzzer_tone(10);
    }

    // Bounce of Player paddle
    if (ball_x - BALL_SIZE <= player_x + PADDLE_WIDTH && ball_y >= player_y && ball_y <= player_y + PADDLE_HEIGHT) {
        ball_dx = -ball_dx;    // Bounce right
        ball_x = player_x + PADDLE_WIDTH + BALL_SIZE;
        buzzer_tone(20);        // Paddle hit tone
    }

    // Bounce of Computer paddle
    if (ball_x + BALL_SIZE >= computer_x && ball_y >= computer_y && ball_y <= computer_y + PADDLE_HEIGHT) {
        ball_dx = -ball_dx;
        ball_x = computer_x - BALL_SIZE;
        buzzer_tone(20);        // Paddle hit tone
    }

    // Player scores
    if (ball_x >= LCD_WIDTH) {
        player_score += 1;
        buzzer_tone(100);       // Computer miss
        flash_led(1);
        display_score();
        reset_ball();
    }

    // Computer scores
    else if (ball_x <= 0) {
        computer_score += 1;     // Player miss
        buzzer_tone(100);
        flash_led(2);
        display_score();
        reset_ball();
    }
    
    LCD_drawCircle(ball_x, ball_y, BALL_SIZE, fg_color);    // Draw new ball
    display_score();
}

void Initialize(void) {
    lcd_init();
    peripheral_init();    
    game_init();
}

// Main Application
int main(void)
{
    Initialize();

    uint8_t ispause = 0;    // Pause state
    uint8_t last_state = (PINC & (1 << PINC3)) ? 1 : 0;
    uint8_t frame_count = 0;
                
    while (1) 
    {   
        uint8_t button_state = (PINC & (1 << PINC3)) ? 1 : 0;   // Current button state

        // Active-LOW pause trigger
        if (last_state == 1 && button_state == 0) {
            ispause = !ispause;

            if (ispause) {
                LCD_drawString(LCD_WIDTH / 2, LCD_HEIGHT / 2, "PAUSE", fg_color, bg_color);
            }
            else {
                LCD_drawString(LCD_WIDTH / 2, LCD_HEIGHT / 2, "PAUSE", bg_color, bg_color);
            }

            _delay_ms(150); // Debounce delay
        }

        last_state = button_state;    // Update on each loop
        
        // TEMP DEBUG: show raw light reading
        uint16_t light = readADC(LDR_CHANNEL);
        char buf[5];
        buf[0] = '0' + (light / 1000) % 10;
        buf[1] = '0' + (light / 100) % 10;
        buf[2] = '0' + (light / 10) % 10;
        buf[3] = '0' + light % 10;
        buf[4] = '\0';
        LCD_drawString(4, LCD_HEIGHT - 12, buf, fg_color, bg_color);

        // Game logic
        if (!ispause) { 
            // Dark mode check every few frames
            if (++frame_count >= THEME_CHECK_FRAMES) {
                frame_count = 0;
                if (update_theme()) redraw_screen();
            }

            update_paddles();
            update_ball();

            // Check Match Win
            if (player_score >= WINNING_SCORE || computer_score >= WINNING_SCORE) {
                if (player_score >= WINNING_SCORE) {
                    LCD_drawString(LCD_WIDTH / 2, LCD_HEIGHT / 2, "PLAYER WINS!", MAGENTA, bg_color);
                    motor_spin();       // Celebration
                }
                else {
                    LCD_drawString(LCD_WIDTH / 2, LCD_HEIGHT / 2, "COMPUTER WINS!", GREEN, bg_color);
                    motor_spin();       // Celebration
                }

                _delay_ms(2000);    // Hold celebration for 2 seconds
                game_init();        // Reset game
            }
        }

        _delay_ms(50);      // Frame rate delay
    }

    return 0;
}