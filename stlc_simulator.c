/* ============================================================================
 * PC-BASED SMART TRAFFIC LIGHT CONTROLLER (STLC) SIMULATION ENGINE
 * Language: ANSI C (Compilable with GCC, Clang, or MSVC)
 * Platform: Cross-Platform Console Application (Windows / Linux / macOS)
 * ============================================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#define sleep_ms(ms) Sleep(ms)
#else
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#define sleep_ms(ms) usleep((ms) * 1000)

// Linux helper function to mimic Windows _kbhit()
int linux_kbhit(void) {
    struct termios oldt, newt;
    int ch;
    int oldf;

    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);

    ch = getchar();

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    fcntl(STDIN_FILENO, F_SETFL, oldf);

    if (ch != EOF) {
        ungetc(ch, stdin);
        return 1;
    }
    return 0;
}
#endif

// FSM State Definitions
typedef enum {
    STATE_S0_NS_GREEN = 0,
    STATE_S1_NS_AMBER,
    STATE_S2_ALL_RED1,
    STATE_S3_EW_GREEN,
    STATE_S4_EW_AMBER,
    STATE_S5_ALL_RED2,
    STATE_S6_PEDESTRIAN,
    STATE_S7_EMERGENCY
} FSMState;

// State Context Stack Structure for Preemption Recovery
typedef struct {
    FSMState savedState;
    int savedTimer;
    bool isSaved;
} InterruptContext;

// Global System Variables
FSMState currentState = STATE_S0_NS_GREEN;
InterruptContext contextStack = {STATE_S0_NS_GREEN, 0, false};
int stateTimerSeconds = 15;
int queueNorthSouth = 12;
int queueEastWest = 5;
bool pedestrianPending = false;
bool emergencyActive = false;

// Function Prototypes
void renderTerminalUI(const char* statusMessage);
void handleInterrupts(void);
void updateFSM(void);
int calculateDynamicDwell(int queueCount);

int main(void) {
    printf("Initializing PC-Based Smart Traffic Light Controller Simulation...\n");
    sleep_ms(1000);

    while (true) {
        handleInterrupts();
        updateFSM();
        renderTerminalUI("System Operating Normally.");
        sleep_ms(1000); // 1-second clock tick
        stateTimerSeconds--;
    }
    return 0;
}

int calculateDynamicDwell(int queueCount) {
    int dwell = 15 + (queueCount * 1);
    if (dwell > 45) dwell = 45;
    return dwell;
}

void triggerKeyAction(char ch) {
    if (ch == 'e' || ch == 'E') {
        if (!emergencyActive) {
            emergencyActive = true;
            contextStack.savedState = currentState;
            contextStack.savedTimer = stateTimerSeconds;
            contextStack.isSaved = true;
            currentState = STATE_S7_EMERGENCY;
            stateTimerSeconds = 20;
        }
    } else if (ch == 'p' || ch == 'P') {
        pedestrianPending = true;
    } else if (ch == 'q' || ch == 'Q') {
        printf("\nSimulation Terminated by User.\n");
        exit(0);
    }
}

void handleInterrupts(void) {
    #ifdef _WIN32
    if (_kbhit()) {
        triggerKeyAction(_getch());
    }
    #else
    if (linux_kbhit()) {
        triggerKeyAction(getchar());
    }
    #endif
}

void updateFSM(void) {
    if (stateTimerSeconds <= 0) {
        if (emergencyActive) {
            emergencyActive = false;
            if (contextStack.isSaved) {
                currentState = contextStack.savedState;
                stateTimerSeconds = contextStack.savedTimer;
                contextStack.isSaved = false;
            }
            return;
        }

        switch (currentState) {
            case STATE_S0_NS_GREEN:
                currentState = STATE_S1_NS_AMBER;
                stateTimerSeconds = 4;
                break;
            case STATE_S1_NS_AMBER:
                currentState = STATE_S2_ALL_RED1;
                stateTimerSeconds = 2;
                break;
            case STATE_S2_ALL_RED1:
                if (pedestrianPending) {
                    currentState = STATE_S6_PEDESTRIAN;
                    stateTimerSeconds = 12;
                    pedestrianPending = false;
                } else {
                    currentState = STATE_S3_EW_GREEN;
                    stateTimerSeconds = calculateDynamicDwell(queueEastWest);
                }
                break;
            case STATE_S3_EW_GREEN:
                currentState = STATE_S4_EW_AMBER;
                stateTimerSeconds = 4;
                break;
            case STATE_S4_EW_AMBER:
                currentState = STATE_S5_ALL_RED2;
                stateTimerSeconds = 2;
                break;
            case STATE_S5_ALL_RED2:
                currentState = STATE_S0_NS_GREEN;
                stateTimerSeconds = calculateDynamicDwell(queueNorthSouth);
                break;
            case STATE_S6_PEDESTRIAN:
                currentState = STATE_S3_EW_GREEN;
                stateTimerSeconds = calculateDynamicDwell(queueEastWest);
                break;
            case STATE_S7_EMERGENCY:
                currentState = STATE_S0_NS_GREEN;
                stateTimerSeconds = 15;
                break;
        }
    }
}

void renderTerminalUI(const char* statusMessage) {
    #ifdef _WIN32
    system("cls");
    #else
    system("clear");
    #endif
    printf("===================================================================\n");
    printf("       PC-BASED SMART TRAFFIC LIGHT CONTROLLER (STLC) - SIMULATOR    \n");
    printf("===================================================================\n");
    printf("ACTIVE FSM STATE: [%d] ", currentState);
    switch(currentState) {
        case STATE_S0_NS_GREEN: printf("NORTH-SOUTH GREEN\n"); break;
        case STATE_S1_NS_AMBER: printf("NORTH-SOUTH AMBER\n"); break;
        case STATE_S2_ALL_RED1: printf("ALL-RED CLEARANCE 1\n"); break;
        case STATE_S3_EW_GREEN: printf("EAST-WEST GREEN\n"); break;
        case STATE_S4_EW_AMBER: printf("EAST-WEST AMBER\n"); break;
        case STATE_S5_ALL_RED2: printf("ALL-RED CLEARANCE 2\n"); break;
        case STATE_S6_PEDESTRIAN: printf("PEDESTRIAN WALK PHASE\n"); break;
        case STATE_S7_EMERGENCY: printf("EMERGENCY CORRIDOR OVERRIDE\n"); break;
    }
    printf("DWELL TIMER REMAINING: %2d Seconds\n", stateTimerSeconds);
    printf("-------------------------------------------------------------------\n");
    printf("TRAFFIC QUEUES: North-South: %2d veh  |  East-West: %2d veh\n", queueNorthSouth, queueEastWest);
    printf("PENDING FLAGS : Pedestrian: %s   |  Emergency: %s\n", pedestrianPending ? "TRUE" : "FALSE", emergencyActive ? "ACTIVE" : "IDLE");
    printf("-------------------------------------------------------------------\n");
    printf("CONTROLS (PC): Press 'e' = Emergency INT0 | 'p' = Pedestrian INT1 | 'q' = Quit\n");
    printf("STATUS LOG   : %s\n", statusMessage);
    printf("===================================================================\n");
}
