# nRF Zephyr zbus - monitor de temperatura

Aplicação Zephyr para a **nRF54L15 DK** que lê a temperatura de um sensor
**BME280** pelo I2C e distribui os dados entre threads usando o
[Zephyr zbus](https://docs.zephyrproject.org/latest/services/zbus/index.html).

## Como funciona

- Uma thread publica um evento (`tick_chan`) a cada 200 ms, conforme
  `CONFIG_TICK_INTERVAL_MS`.
- O listener alterna o LED1 a cada evento.
- A thread do sensor recebe o evento, lê a temperatura ambiente do BME280 e
  publica o valor em `temp_chan`.
- A thread de processamento acende o LED0 quando a temperatura está acima do
  limite configurado por `CONFIG_TEMPERATURE_THRESHOLD` (**25 °C** por padrão
  neste projeto) e o apaga caso contrário.
- A thread de logging registra cada temperatura no console.

```mermaid
flowchart TD
    Timer["Thread do timer<br/>a cada CONFIG_TICK_INTERVAL_MS"] -->|"publica tick_chan"| Tick["Canal tick_chan"]
    Tick --> LedListener["Listener do LED1"]
    LedListener -->|"alterna"| LED1["LED1"]
    Tick --> SensorSub["Subscriber do sensor"]
    SensorSub --> SensorThread["Thread do sensor"]
    SensorThread -->|"lê temperatura"| BME280["BME280<br/>I2C21"]
    SensorThread -->|"publica temperatura"| Temp["Canal temp_chan"]
    Temp --> ProcessSub["Subscriber de processamento"]
    ProcessSub --> ProcessThread["Thread de processamento"]
    ProcessThread -->|"temperatura > 25 °C"| LED0["LED0"]
    Temp --> LoggerSub["Message subscriber"]
    LoggerSub --> LoggerThread["Thread de logging"]
    LoggerThread --> Console["Console / logs"]
```

## Hardware

- **Placa:** nRF54L15 DK
- **Sensor:** BME280 no endereço I2C `0x76`
- **Barramento:** I2C21, com SDA em P1.12 e SCL em P1.11
- **Indicadores:** LED0 indica se a temperatura está acima do limite; LED1
  alterna a cada tick (200 ms por padrão)

O overlay `nrf54l15dk_nrf54l15_cpuapp.overlay` habilita o I2C21, configura os
pinos e declara o BME280. Os LEDs usam os aliases `led0` e `led1` definidos
pela descrição da placa.

## Configuração Kconfig

As opções da aplicação estão em `prj.conf`:

```conf
CONFIG_ZBUS=y
CONFIG_ZBUS_MSG_SUBSCRIBER=y

CONFIG_LOG=y
CONFIG_SENSOR=y
CONFIG_I2C=y
CONFIG_CBPRINTF_FP_SUPPORT=y

CONFIG_TEMPERATURE_THRESHOLD=25
CONFIG_TICK_INTERVAL_MS=200
```

- `CONFIG_ZBUS`: habilita o zbus; `CONFIG_ZBUS_MSG_SUBSCRIBER` habilita os
  message subscribers usados pelo logger.
- `CONFIG_LOG`: habilita o sistema de logging.
- `CONFIG_SENSOR` e `CONFIG_I2C`: habilitam as APIs de sensor e I2C usadas para
  comunicar com o BME280.
- `CONFIG_CBPRINTF_FP_SUPPORT`: permite formatar valores de ponto flutuante na
  mensagem de temperatura do log.
- `CONFIG_TEMPERATURE_THRESHOLD`: limite em °C para controlar o LED0.
- `CONFIG_TICK_INTERVAL_MS`: intervalo, em milissegundos, entre as publicações
  de `tick_chan`.

## Compilar e executar

Com o ambiente do Zephyr ou nRF Connect SDK configurado e `west` disponível:

```sh
west build -b nrf54l15dk/nrf54l15/cpuapp .
west flash
```

Para acompanhar as mensagens de temperatura, abra o console serial da placa.
