#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/zbus/zbus.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/gpio.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

#define LED0_NODE DT_ALIAS(led0)
#define LED1_NODE DT_ALIAS(led1)

static const struct gpio_dt_spec led0 = GPIO_DT_SPEC_GET(LED0_NODE, gpios);
static const struct gpio_dt_spec led1 = GPIO_DT_SPEC_GET(LED1_NODE, gpios);

//static const struct device *bmp180 = DEVICE_DT_GET(DT_NODELABEL(bmp180));
static const struct device *bmp180 = DEVICE_DT_GET_ONE(bosch_bme280);

#define TEMP_THRESHOLD CONFIG_TEMPERATURE_THRESHOLD

static void led1_callback(const struct zbus_channel *chan)
{
        gpio_pin_toggle_dt(&led1);
}

ZBUS_LISTENER_DEFINE(led1_listener, led1_callback);
ZBUS_SUBSCRIBER_DEFINE(sensor_sub, 4);

ZBUS_CHAN_DEFINE(tick_chan,
                bool,
                NULL,
                NULL,
                ZBUS_OBSERVERS(led1_listener, sensor_sub),
                ZBUS_MSG_INIT(false));

ZBUS_SUBSCRIBER_DEFINE(process_sub, 1);
ZBUS_MSG_SUBSCRIBER_DEFINE(logger_sub);

ZBUS_CHAN_DEFINE(temp_chan,
                float,
                NULL,
                NULL,
                ZBUS_OBSERVERS(process_sub, logger_sub),
                ZBUS_MSG_INIT(0.0f));

void timer_thread(void)
{
        bool tick = true;
        while (1) {
                k_msleep(CONFIG_TICK_INTERVAL_MS);
                zbus_chan_pub(&tick_chan, &tick, K_NO_WAIT);
        }
}

void sensor_thread(void)
{
        const struct zbus_channel *chan;
        struct sensor_value temp_val;
        float temp;

        while (1)
        {
                zbus_sub_wait(&sensor_sub, &chan, K_FOREVER);
                if (chan == &tick_chan) {
                        if (sensor_sample_fetch(bmp180) == 0 && sensor_channel_get(bmp180, SENSOR_CHAN_AMBIENT_TEMP, &temp_val) == 0) {
                                temp = sensor_value_to_double(&temp_val);
                                zbus_chan_pub(&temp_chan, &temp, K_NO_WAIT);
                        }
                        else {
                                LOG_ERR("Failed to fetch BMP180 data");
                        }

                }
        }
        
}

void process_thread(void)
{
        const struct zbus_channel *chan;
        float temp;

        while (1)
        {
                zbus_sub_wait(&process_sub, &chan, K_FOREVER);
                if (chan == &temp_chan) {
                        if (zbus_chan_read(&temp_chan, &temp, K_NO_WAIT) == 0) {
                                gpio_pin_set_dt(&led0, temp > TEMP_THRESHOLD);
                        }
                }
        }
}

void logger_thread(void)
{
        const struct zbus_channel *chan;
        float temp;

        while (1)
        {
                zbus_sub_wait_msg(&logger_sub, &chan, &temp, K_FOREVER);
                if (chan == &temp_chan) {
                       LOG_INF("Temperature: %.2f C", temp);
                }
        }
}

#define STACK_SIZE 1024
#define PRIORITY 5

K_THREAD_DEFINE(timer_tid, STACK_SIZE, timer_thread, NULL, NULL, NULL, PRIORITY, 0, 0);
K_THREAD_DEFINE(sensor_tid, STACK_SIZE, sensor_thread, NULL, NULL, NULL, PRIORITY, 0, 0);
K_THREAD_DEFINE(process_tid, STACK_SIZE, process_thread, NULL, NULL, NULL, PRIORITY, 0, 0);
K_THREAD_DEFINE(logger_tid, STACK_SIZE, logger_thread, NULL, NULL, NULL, PRIORITY, 0, 0);

int main(void)
{
        if (!device_is_ready(bmp180)) {
                LOG_ERR("BMP180 device not ready");
                return -ENODEV;
        }

        if (!device_is_ready(led0.port)) {
                LOG_ERR("LED0 device not ready");
                return -ENODEV;
        }

        if (!device_is_ready(led1.port)) {
                LOG_ERR("LED1 device not ready");
                return -ENODEV;
        }

        int ret = gpio_pin_configure_dt(&led0, GPIO_OUTPUT_INACTIVE);
        if (ret != 0) {
                LOG_ERR("Failed to configure LED0");
                return ret;
        }

        ret = gpio_pin_configure_dt(&led1, GPIO_OUTPUT_INACTIVE);
        if (ret != 0) {
                LOG_ERR("Failed to configure LED1");
                return ret;
        }

        return 0;
}
