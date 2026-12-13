
#ifdef OLED042
#define BUTTON_PIN (GPIO_NUM_3)
#define I2C_SDA_PIN (GPIO_NUM_5)
#define I2C_SCL_PIN (GPIO_NUM_6)
#else
#define BUTTON_PIN (GPIO_NUM_0)
#define I2C_SDA_PIN (GPIO_NUM_8)
#define I2C_SCL_PIN (GPIO_NUM_9)
#endif