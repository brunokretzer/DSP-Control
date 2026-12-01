/*
 * PI Trifasico
 *
 *  Created on: September 2024
 *      Author: Pedro Sachs e Nelson Yamaguti
 */

#include "Peripheral_Setup.h"
#include "math.h"


double t = 0;
int k = 0;
int i = 0;
float duty = 0.5;

//#define AO2 0.922399998
//#define AO3 0.922500014
//#define AO4 0.925999999
//#define AO5 0.928
//#define AO7 0.922
//#define AO8 0.930899978



// ----------------------------------------- Ganhos de conversão ----------------------------------------- //

#define Qadc __divf32(3, 4095)
#define Qvi __divf32(200, 3)
#define Qvv 800.0
#define offset_corrente -100.0
#define offset_tensao -1200.0

#define Fs 6e3
#define SYSCLK 200e6
//#define alpha_f 0.3859// -> filtro 1a ordem para fc = 600Hz
//// #define alpha_f 0.1732// -> filtro 1a ordem para fc = 200Hz
int TBPRD;
#define Ts __divf32(1,Fs)
#define Fref 60
#define Tref __divf32(1,Fref)
#define Wref 2*M_PI*Fref
#define Vref_pico __sqrt(2)*220
#define m 0.82 //coeficiente de modulação // o deadband do switch tira 4.9% do coeficiente de modulação pra 6k (8.16us)
#define fc_filtro_AC 600.0
#define fc_filtro_DC 60.0

bool aquisicao;

// ilx = corrente na carga e ix = corrente no indutor
// Sinais Originais
float va, vb, vb_bits, vc, vc_bits, ia, ib, ib_bits, ic, ic_bits, ila, ilb, ilc, vdc, idc;
// Sinais Filtrados (_f)
float va_f, vb_f, vc_f, ia_f, ib_f, ic_f, ila_f, ilb_f, ilc_f, vdc_f, idc_f;
// Histórico de Filtragem (_f_old como vetores)
float va_f_old[1], vb_f_old[1], vc_f_old[1], ia_f_old[1], ib_f_old[1], ic_f_old[1];
float ila_f_old[1], ilb_f_old[1], ilc_f_old[1], vdc_f_old[1], idc_f_old[1];

// Buffers de Tensão AC (100 amostras cada)
float plot_v_a[100], plot_v_b[100], plot_v_c[100], plot_v_a_f[100], plot_v_b_f[100], plot_v_c_f[100];

// Buffers de Corrente AC - i_l (100 amostras cada)
float plot_il_a[100], plot_il_b[100], plot_il_c[100], plot_il_a_f[100], plot_il_b_f[100], plot_il_c_f[100];

// Buffers de Corrente AC - i (100 amostras cada)
float plot_i_a[100], plot_i_b[100], plot_i_c[100], plot_i_a_f[100], plot_i_b_f[100], plot_i_c_f[100];

// Buffers de Variáveis DC (100 amostras cada)
float plot_v_dc[100], plot_i_dc[100], plot_v_dc_f[100], plot_i_dc_f[100];

// --- Variáveis de Média (11 sinais filtrados) ---
float mean_v_a, mean_v_b, mean_v_c;
float mean_il_a, mean_il_b, mean_il_c;
float mean_i_a, mean_i_b, mean_i_c;
float mean_v_dc, mean_i_dc;

// Variável auxiliar para o laço de soma
int i_mean;

// Inicio - Trecho codigo 1 - Média da média

#define CAL_BLOCOS 120U

enum {
    CAL_VA, CAL_VB, CAL_VC,
    CAL_IA, CAL_IB, CAL_IC,
    CAL_ILA, CAL_ILB, CAL_ILC,
    CAL_VDC, CAL_IDC,
    CAL_CANAIS
};

/* CCS: escreva 1 para iniciar. 2 = capturando. 0 = parado. */
volatile unsigned int calibra_zero = 0U;
volatile unsigned int zero_cal_pronto = 0U;
volatile float zero_cal[CAL_CANAIS] = {0.0f};

static unsigned int blocos_cal = 0U;
static float soma_cal[CAL_CANAIS];

// Fim - Trecho codigo 1 - Média da média


float alpha_f;
int e_GDA, e_GDB, e_GDC, e_acum;

int db = 10;
bool resetIGBT = 0;

float senoa, senob, senoc, senoa_norm, senob_norm, senoc_norm;

__interrupt void isr_adc(void);                     // Declare ADC interrupt

void desativa_PWM() {
    EALLOW; // Habilita escrita em registradores protegidos

    // --- Sequência de RESET (Baixar para 0V) ---

    // GPIO 0
    GpioCtrlRegs.GPADIR.bit.GPIO0 = 1;   // Configura como Saída
    GpioDataRegs.GPADAT.bit.GPIO0 = 0;   // Manda zero pra saída
    GpioCtrlRegs.GPAMUX1.bit.GPIO0 = 0;  // Configura como GPIO
    GpioDataRegs.GPADAT.bit.GPIO0 = 0;   // Manda zero pra saída

    // GPIO 1
    GpioCtrlRegs.GPADIR.bit.GPIO1 = 1;
    GpioDataRegs.GPADAT.bit.GPIO1 = 0;
    GpioCtrlRegs.GPAMUX1.bit.GPIO1 = 0;
    GpioDataRegs.GPADAT.bit.GPIO1 = 0;

    // GPIO 2
    GpioCtrlRegs.GPADIR.bit.GPIO2 = 1;
    GpioDataRegs.GPADAT.bit.GPIO2 = 0;
    GpioCtrlRegs.GPAMUX1.bit.GPIO2 = 0;
    GpioDataRegs.GPADAT.bit.GPIO2 = 0;

    // GPIO 3
    GpioCtrlRegs.GPADIR.bit.GPIO3 = 1;
    GpioDataRegs.GPADAT.bit.GPIO3 = 0;
    GpioCtrlRegs.GPAMUX1.bit.GPIO3 = 0;
    GpioDataRegs.GPADAT.bit.GPIO3 = 0;

    // GPIO 4
    GpioCtrlRegs.GPADIR.bit.GPIO4 = 1;
    GpioDataRegs.GPADAT.bit.GPIO4 = 0;
    GpioCtrlRegs.GPAMUX1.bit.GPIO4 = 0;
    GpioDataRegs.GPADAT.bit.GPIO4 = 0;

    // GPIO 5
    GpioCtrlRegs.GPADIR.bit.GPIO5 = 1;
    GpioDataRegs.GPADAT.bit.GPIO5 = 0;
    GpioCtrlRegs.GPAMUX1.bit.GPIO5 = 0;
    GpioDataRegs.GPADAT.bit.GPIO5 = 0;

    EDIS; // Desabilita escrita
}

void reativa_PWM() {

    EALLOW; // Habilita escrita

    // --- Retornar para PWM (MUX = 1) ---

    // GPIO 0
    GpioCtrlRegs.GPAMUX1.bit.GPIO0 = 1;

    // GPIO 1
    GpioCtrlRegs.GPAMUX1.bit.GPIO1 = 1;

    // GPIO 2
    GpioCtrlRegs.GPAMUX1.bit.GPIO2 = 1;

    // GPIO 3
    GpioCtrlRegs.GPAMUX1.bit.GPIO3 = 1;

    // GPIO 4
    GpioCtrlRegs.GPAMUX1.bit.GPIO4 = 1;

    // GPIO 5
    GpioCtrlRegs.GPAMUX1.bit.GPIO5 = 1;

    EDIS; // Desabilita escrita
}


int main(void)
{
    InitSysCtrl();                                 // Initialize System Control:
    DINT;
    // Disable CPU interrupts
    InitPieCtrl(); // Initialize the PIE control registers to their default state
    IER = 0x0000;                                   // Disable CPU interrupts
    IFR = 0x0000;                              // Clear all CPU interrupt flags:
    InitPieVectTable();                       // Initialize the PIE vector table

    TBPRD = (int)__divf32(SYSCLK, 4*Fs);

    Setup_GPIO();                                   // Set the GPIO
    Setup_ePWM();                                   // Set the ePWM
    Setup_ADC();                                    // Set the ADC

    e_acum = 0;
//    senoa = 0.5*TBPRD; // __sin(2*M_PI*Fref*t);
//    senob = 0.5*TBPRD; // __sin(2*M_PI*Fref*t + __divf32(2,3)*M_PI);
//    senoc = 0.5*TBPRD; // __sin(2*M_PI*Fref*t - __divf32(2,3)*M_PI);
    alpha_f = 2*M_PI*fc_filtro_AC*Ts;
    alpha_f /= (2*M_PI*fc_filtro_AC*Ts+1);

    EALLOW;
    PieVectTable.ADCA1_INT = &isr_adc; // Redirect isr_adc function address to ADCA1_INT interrupt
    PieCtrlRegs.PIEIER1.bit.INTx1 = 1; // Set IFR for INT1 in PIE group 1 -> row 1, column 1 (ADCA1)
    EDIS;
    IER |= M_INT1;                           // Enable Interrupt group 1 (ADCA1)
    EINT;    // Enable Global interrupt INTM
    ERTM;    // Enable Global realtime interrupt DBGM


}

__interrupt void isr_adc(void){

    //Trigger pra iniciar a coleta de dados:
    aquisicao = GpioDataRegs.GPDDAT.bit.GPIO123;

//    va = ((float) AdcbResultRegs.ADCRESULT1) * Qadc * Qvv + offset_tensao +64; //pin 28 ADCINB2
//    va_f = ((float) alpha_f*va + (1-alpha_f)*va_f_old[0]);
//    va_f_old[0] = va_f;
//    vb = ((float) AdccResultRegs.ADCRESULT1) * Qadc * Qvv + offset_tensao +55+4; //pin 27 ADCINC2
//    vc = ((float) AdcaResultRegs.ADCRESULT1) * Qadc * Qvv + offset_tensao +41+10; //pin 26 ADCINA3
//
//    ia = ((float) AdcaResultRegs.ADCRESULT0) * Qadc * Qvi + offset_corrente +6.2-1.7; //pin 69 ADCINA4
//    ia_f = ((float) alpha_f*ia + (1-alpha_f)*ia_f_old);
//    ia_f_old = ia_f;
//    ib = ((float) AdcbResultRegs.ADCRESULT0) * Qadc * Qvi + offset_corrente +2.8-2; //pin 68 ADCINB4
//    ic = ((float) AdccResultRegs.ADCRESULT0) * Qadc * Qvi + offset_corrente +4-1.8; //pin 67 ADCINC4
//
//    idc = ((float) AdcaResultRegs.ADCRESULT2) * Qadc * Qvi + offset_corrente +5-1.6; //pin 66 ADCINA5
//    vdc = ((float) AdcbResultRegs.ADCRESULT2) * Qadc * Qvv + offset_tensao -26.5+13; //pin 25 ADCINB3
//
//    ila = ((float) AdcaResultRegs.ADCRESULT3) * Qadc * Qvi + offset_corrente +4.9-1.8; //pin 23 ADCIN14 (Old ADCINA0 - pin 30)
//    ila_f = ((float) alpha_f*ila + (1-alpha_f)*ila_f_old);
//    ila_f_old = ila_f;
//    ilb = ((float) AdccResultRegs.ADCRESULT2) * Qadc * Qvi + offset_corrente +0.6-1.8; //pin 24 ADCINC3
//    ilc = ((float) AdccResultRegs.ADCRESULT3) * Qadc * Qvi + offset_corrente +5.1-1.6; //pin 64 ADCINC5

    // --- TENSÕES AC ---
    va = ((float)AdcbResultRegs.ADCRESULT1) * Qadc * Qvv
         + offset_tensao
         - (zero_cal_pronto != 0U ? zero_cal[CAL_VA] : 0.0f);

    va_f = (alpha_f * va + (1 - alpha_f) * va_f_old[0]);
    va_f_old[0] = va_f;

    vb = ((float)AdccResultRegs.ADCRESULT1) * Qadc * Qvv
         + offset_tensao
         - (zero_cal_pronto != 0U ? zero_cal[CAL_VB] : 0.0f);
    vb_bits = ((float) AdccResultRegs.ADCRESULT1);
    vb_f = (alpha_f * vb + (1 - alpha_f) * vb_f_old[0]);
    vb_f_old[0] = vb_f;

    vc = ((float)AdcaResultRegs.ADCRESULT1) * Qadc * Qvv
         + offset_tensao
         - (zero_cal_pronto != 0U ? zero_cal[CAL_VC] : 0.0f);
    vc_bits = ((float) AdcaResultRegs.ADCRESULT1);
    vc_f = (alpha_f * vc + (1 - alpha_f) * vc_f_old[0]);
    vc_f_old[0] = vc_f;

    // --- CORRENTES AC (Saída) ---
    ia = ((float)AdcaResultRegs.ADCRESULT0) * Qadc * Qvi
         + offset_corrente
         - (zero_cal_pronto != 0U ? zero_cal[CAL_IA] : 0.0f);
    ia_f = (alpha_f * ia + (1 - alpha_f) * ia_f_old[0]);
    ia_f_old[0] = ia_f;

    ib = ((float)AdcbResultRegs.ADCRESULT0) * Qadc * Qvi
         + offset_corrente
         - (zero_cal_pronto != 0U ? zero_cal[CAL_IB] : 0.0f);
    ib_bits = ((float) AdcbResultRegs.ADCRESULT0);
    ib_f = (alpha_f * ib + (1 - alpha_f) * ib_f_old[0]);
    ib_f_old[0] = ib_f;

    ic = ((float)AdccResultRegs.ADCRESULT0) * Qadc * Qvi
         + offset_corrente
         - (zero_cal_pronto != 0U ? zero_cal[CAL_IC] : 0.0f);
    ic_f = (alpha_f * ic + (1 - alpha_f) * ic_f_old[0]);
    ic_f_old[0] = ic_f;

    // --- CORRENTES AC (Indutor L) ---
    ila = ((float)AdcaResultRegs.ADCRESULT3) * Qadc * Qvi
          + offset_corrente
          - (zero_cal_pronto != 0U ? zero_cal[CAL_ILA] : 0.0f);
    ila_f = (alpha_f * ila + (1 - alpha_f) * ila_f_old[0]);
    ila_f_old[0] = ila_f;

    ilb = ((float)AdccResultRegs.ADCRESULT2) * Qadc * Qvi
          + offset_corrente
          - (zero_cal_pronto != 0U ? zero_cal[CAL_ILB] : 0.0f);
    ilb_f = (alpha_f * ilb + (1 - alpha_f) * ilb_f_old[0]);
    ilb_f_old[0] = ilb_f;

    ilc = ((float)AdccResultRegs.ADCRESULT3) * Qadc * Qvi
          + offset_corrente
          - (zero_cal_pronto != 0U ? zero_cal[CAL_ILC] : 0.0f);
    ilc_f = (alpha_f * ilc + (1 - alpha_f) * ilc_f_old[0]);
    ilc_f_old[0] = ilc_f;

    // --- VARIÁVEIS DC ---
    idc = ((float)AdcaResultRegs.ADCRESULT2) * Qadc * Qvi
          + offset_corrente
          - (zero_cal_pronto != 0U ? zero_cal[CAL_IDC] : 0.0f);
    idc_f = (alpha_f * idc + (1 - alpha_f) * idc_f_old[0]);
    idc_f_old[0] = idc_f;

    vdc = ((float)AdcbResultRegs.ADCRESULT2) * Qadc * Qvv
          + offset_tensao
          - (zero_cal_pronto != 0U ? zero_cal[CAL_VDC] : 0.0f);
    vdc_f = (alpha_f * vdc + (1 - alpha_f) * vdc_f_old[0]);
    vdc_f_old[0] = vdc_f;

    // --- ATRIBUIÇÃO PARA PLOTS (Índice k) ---
    plot_v_a[k] = va; plot_v_b[k] = vb; plot_v_c[k] = vc;
    plot_v_a_f[k] = va_f; plot_v_b_f[k] = vb_f; plot_v_c_f[k] = vc_f;

    plot_il_a[k] = ila; plot_il_b[k] = ilb; plot_il_c[k] = ilc;
    plot_il_a_f[k] = ila_f; plot_il_b_f[k] = ilb_f; plot_il_c_f[k] = ilc_f;

    plot_i_a[k] = ia; plot_i_b[k] = ib; plot_i_c[k] = ic;
    plot_i_a_f[k] = ia_f; plot_i_b_f[k] = ib_f; plot_i_c_f[k] = ic_f;

    plot_v_dc[k] = vdc; plot_i_dc[k] = idc;
    plot_v_dc_f[k] = vdc_f; plot_i_dc_f[k] = idc_f;

    // Zerar acumuladores
    mean_v_a = 0; mean_v_b = 0; mean_v_c = 0;
    mean_il_a = 0; mean_il_b = 0; mean_il_c = 0;
    mean_i_a = 0; mean_i_b = 0; mean_i_c = 0;
    mean_v_dc = 0; mean_i_dc = 0;

    // Somatório dos 100 elementos (Baseado nos vetores _f)
    for(i_mean = 0; i_mean < 100; i_mean++) {
        mean_v_a  += plot_v_a_f[i_mean];
        mean_v_b  += plot_v_b_f[i_mean];
        mean_v_c  += plot_v_c_f[i_mean];

        mean_il_a += plot_il_a_f[i_mean];
        mean_il_b += plot_il_b_f[i_mean];
        mean_il_c += plot_il_c_f[i_mean];

        mean_i_a  += plot_i_a_f[i_mean];
        mean_i_b  += plot_i_b_f[i_mean];
        mean_i_c  += plot_i_c_f[i_mean];

        mean_v_dc += plot_v_dc_f[i_mean];
        mean_i_dc += plot_i_dc_f[i_mean];
    }

    // Divisão pelo número de amostras (100)
    mean_v_a  /= 100.0f; mean_v_b  /= 100.0f; mean_v_c  /= 100.0f;
    mean_il_a /= 100.0f; mean_il_b /= 100.0f; mean_il_c /= 100.0f;
    mean_i_a  /= 100.0f; mean_i_b  /= 100.0f; mean_i_c  /= 100.0f;
    mean_v_dc /= 100.0f; mean_i_dc /= 100.0f;

    //Trecho 2 da média - inicio
    if (k == 99 && calibra_zero != 0U) {
        unsigned int canal;

        if (calibra_zero == 1U) {
            zero_cal_pronto = 0U;  // inserir aqui
            /* Espera terminar o bloco que já estava em andamento. */
            for (canal = 0U; canal < CAL_CANAIS; canal++) {
                soma_cal[canal] = 0.0f;
            }

            blocos_cal = 0U;
            calibra_zero = 2U;
        } else if (calibra_zero == 2U) {
            const float media_bloco[CAL_CANAIS] = {
                mean_v_a,  mean_v_b,  mean_v_c,
                mean_i_a,  mean_i_b,  mean_i_c,
                mean_il_a, mean_il_b, mean_il_c,
                mean_v_dc, mean_i_dc
            };

            for (canal = 0U; canal < CAL_CANAIS; canal++) {
                soma_cal[canal] += media_bloco[canal];
            }

            blocos_cal++;

            if (blocos_cal == CAL_BLOCOS) {
                for (canal = 0U; canal < CAL_CANAIS; canal++) {
                    zero_cal[canal] = soma_cal[canal] / (float)CAL_BLOCOS;
                }
                zero_cal_pronto = 1U;
                calibra_zero = 0U;
            }
        }
    }
    //Trecho 2 da média - fim

    e_GDA = GpioDataRegs.GPADAT.bit.GPIO6;
    e_GDB = GpioDataRegs.GPADAT.bit.GPIO7;
    e_GDC = GpioDataRegs.GPADAT.bit.GPIO8;
    e_acum += e_GDA+e_GDB+e_GDC;

    senoa_norm = m*__sin(Wref*t);  // a é o c da placa (direita)
    senob_norm = m*__sin(Wref*t + __divf32(2.0,3.0)*M_PI);
    senoc_norm = m*__sin(Wref*t - __divf32(2.0,3.0)*M_PI);

    senoa = 1 + senoa_norm;
    senoa *= 0.5*TBPRD;
    senob = 1 + senob_norm;
    senob *= 0.5*TBPRD;
    senoc = 1 + senoc_norm;
    senoc *= 0.5*TBPRD;

//    senoa = m*TBPRD;
//    senob = m*TBPRD;
//    senoc = m*TBPRD;

//    senoa = 0.5*TBPRD;
//    senob = 0.5*TBPRD;
//    senoc = 0.5*TBPRD;

//    EPwm1Regs.CMPA.bit.CMPA = duty*TBPRD; //senoa;
//    EPwm2Regs.CMPA.bit.CMPA = duty*TBPRD; // senob;
//    EPwm3Regs.CMPA.bit.CMPA = duty*TBPRD; // senoc;


    EPwm1Regs.CMPA.bit.CMPA = senoa;
    EPwm2Regs.CMPA.bit.CMPA = senob;
    EPwm3Regs.CMPA.bit.CMPA = senoc;

    t += Ts;
    if (t >= Tref){
        t -= Tref;
    }

    k += 1;
    if (k >= 100){
        k = 0;
    }

    if (resetIGBT) {
        EPwm1Regs.DBFED.bit.DBFED = 1000;
        EPwm2Regs.DBFED.bit.DBFED = 1000;
        EPwm3Regs.DBFED.bit.DBFED = 1000;
        EPwm1Regs.DBRED.bit.DBRED = 1000;
        EPwm2Regs.DBRED.bit.DBRED = 1000;
        EPwm3Regs.DBRED.bit.DBRED = 1000;
        resetIGBT = 0;
    }
    else
    {
        EPwm1Regs.DBFED.bit.DBFED = 000;
        EPwm2Regs.DBFED.bit.DBFED = 000;
        EPwm3Regs.DBFED.bit.DBFED = 000;
        EPwm1Regs.DBRED.bit.DBRED = 000;
        EPwm2Regs.DBRED.bit.DBRED = 000;
        EPwm3Regs.DBRED.bit.DBRED = 000;
    }

    //Interrupcao
    AdcaRegs.ADCINTFLGCLR.bit.ADCINT1 = 1;          // Clear INT1 flag
    PieCtrlRegs.PIEACK.all = PIEACK_GROUP1;
}


// OBS primeiro definir a direção dos GPIOs como 1 (saídas). Pelo q vi, quando define o GpioCtrlRegs.GPAMUX1.bit.GPIO0 pra 0 (ativa gpio/desativa pwm), a saída vai pra zero automaticamente se antes tiver dado o valor zero pra GpioDataRegs.GPADAT.bit.GPIO0;, mas vale forçar o valor antes e depois
// colocar um dbfed ou red em 300 já reseta!
