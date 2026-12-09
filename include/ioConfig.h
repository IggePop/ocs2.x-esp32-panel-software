#pragma once
// Import structs etc from espui_handler.h
// #include <espui_handler.h>
#include <Bounce2.h>
#include <Ewma.h>

// These are the inputs of the pcb
enum Inputs {
    in_joystickX,
    in_joystickY,
    in_joystickZ,
    in_feedrate,
    in_rotationSpeed,
    in_okButton,
    in_autosquareButton,
    in_motorStartButton,
    in_programStartButton,
    in_axisXSelect,
    in_axisYSelect,
    in_axisZSelect,
    in_button1,
    in_button2,
    in_button3,
    in_button4,
    in_menu
};

// These are the functions which can be assigned to an input
// Order is critical and has to match the allInputFunctions array!!
enum InputFunctions {
    func_joystickX,
    func_joystickY,
    func_joystickZ,
    func_feedrate,
    func_rotationSpeed,
    func_ok,
    func_autosquare,
    func_motorStart,
    func_programStart,
    func_axisXSelect,
    func_axisYSelect,
    func_axisZSelect,
    func_ena,
    func_speed1,
    func_speed2,
    func_output1,
    func_output2,
    func_output3,
    func_output4,
    func_menu,
    func_coldend_in_mist,
    func_coldend_in_fast,
    func_coldend_in_air,
    func_coldend_pot_spit,
    func_coldend_pot_mist,
    func_empty
};

// Names of the input functions. Defined once in ioConfig.cpp - as "static" in this header every .cpp file had its own
// copy of all strings in RAM. Order of allInputFunctions has to match the InputFunctions enum.
extern String allInputFunctions[InputFunctions::func_empty + 1];
extern String digitalInputFunctions[19];
extern String analogInputFunctions[8];

enum GPIO_TYPE {
    GPIO_TYPE_INPUT,
    GPIO_TYPE_INPUT_PULLUP,
    GPIO_TYPE_INPUT_PULLUP_BOUNCE,
    GPIO_TYPE_OUTPUT,
    GPIO_TYPE_ANALOG,
};

class GPIO_CLASS {
  private:
    bool active = false;

  public:
    // true if the input has to be updated regularly (debounced button or filtered analog input)
    bool           polled = false;
    InputFunctions function;
    GPIO_TYPE      type;
    uint8_t        pin;
    Bounce         button       = Bounce();
    Ewma           analogFilter = Ewma(0.1);

    void setPin(uint8_t pin);
    void setFunction(InputFunctions function);
    void setType(GPIO_TYPE type);
    void init();

    uint16_t read();
    // Called regularly by the IOCONFIG update task
    void update();
};

class IOCONFIG {
  private:
    // 16 GPIOs - see enum Inputs
    GPIO_CLASS gpio[16];
    // One task updates all inputs. Before, every input had its own task (17 tasks, ~34 kB RAM).
    TaskHandle_t updateTaskHandle = nullptr;
    static void  updateTask(void *pvParameters);

  public:
    IOCONFIG();
    void        setFunction(Inputs input, InputFunctions function);
    bool        hasFunction(InputFunctions function);
    GPIO_CLASS *getGPIO(Inputs input);
    GPIO_CLASS *getGPIOByFunction(InputFunctions function);
};

extern IOCONFIG ioConfig;
