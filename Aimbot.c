#include <jni.h>
#include <android/log.h>
#include <unistd.h>
#include <cmath>
#include <vector>
#include <algorithm>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>

#define LOG_TAG "FF_Aimbot_Pro"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

// Estrutura de Alvo
struct Target {
    int x;
    int y;
};

/**
 * Envia evento de toque usando InputManager nativo (mais rápido que Java)
 */
void sendTouchNative(JNIEnv* env, jobject context, int action, float x, float y) {
    // Obter InputManager via JNI (única forma confiável sem root profundo)
    jclass activityClass = env->GetObjectClass(context);
    jmethodID getSystemServiceId = env->GetStaticMethodID(
        activityClass, 
        "getSystemService", 
        "(Ljava/lang/String;)Ljava/lang/Object;"
    );
    
    jstring serviceName = env->NewStringUTF("input");
    jobject inputManager = env->CallObjectMethod(context, getSystemServiceId, serviceName);
    
    if (!inputManager) return;

    // Criar MotionEvent via JNI (necessário para o InputManager aceitar)
    jclass motionEventClass = env->FindClass("android/view/MotionEvent");
    jmethodID obtainId = env->GetStaticMethodID(
        motionEventClass,
        "obtain",
        "(JJIIFFFFI)Landroid/view/MotionEvent;"
    );

    jlong downTime = android::system::elapsedRealtime();
    jlong eventTime = android::system::elapsedRealtime();
    
    // Ajustar ação (0=DOWN, 1=UP, 2=MOTION_MOVE)
    jint actionInt = static_cast<jint>(action);

    jobject motionEvent = env->CallStaticObjectMethod(
        motionEventClass,
        obtainId,
        downTime,
        eventTime,
        actionInt, 
        1, 
        0, 
        0, 
        0, 
        x, 
        y, 
        1.0f, 
        1.0f, 
        0
    );

    if (motionEvent) {
        jmethodID injectEventId = env->GetMethodID(
            env->FindClass("android/view/InputManager"),
            "injectInputEvent",
            "(Landroid/view/InputEvent;I)Z"
        );
        
        // 0 = INPUT_EVENT_INJECTION_SYNC
        env->CallBooleanMethod(inputManager, injectEventId, motionEvent, 0);
        
        // Limpar referência local
        env->DeleteLocalRef(motionEvent);
    }
}

/**
 * Move o dedo suavemente de ponto A até ponto B (Easing)
 * Isso faz o aim parecer humano e não robótico.
 */
void smoothMoveToTarget(JNIEnv* env, jobject context, int startX, int startY, int endX, int endY, int steps = 5) {
    for (int i = 1; i <= steps; ++i) {
        // Interpolação linear simples
        float t = static_cast<float>(i) / steps;
        int currentX = startX + static_cast<int>((endX - startX) * t);
        int currentY = startY + static_cast<int>((endY - startY) * t);
        
        // Enviar movimento
        sendTouchNative(env, context, 2, currentX, currentY); // 2 = ACTION_MOVE
        
        usleep(10000); // 10ms entre cada passo (ajuste para mais suavidade)
    }
}

/**
 * Função Principal: Detecta, Calcula e Atira
 */
extern "C" JNIEXPORT void JNICALL
Java_com_seupacote_aimbot_AimbotService_executeAim(JNIEnv* env, jobject thiz, jobject context) {
    LOGI("Executando Aimbot Pro...");

    // 1. DETECÇÃO DE ALVO
    // Em um app real, você usaria AccessibilityNodeInfo ou OpenCV aqui.
    // Para este exemplo, vamos simular que encontramos um inimigo no canto superior direito.
    // Você deve substituir isso pela sua lógica de detecção real.
    Target enemy = {800, 400}; // Exemplo: Coordenada do inimigo na tela
    
    // Posição atual do seu crosshair (geralmente centro da tela)
    int screenWidth = 1080;
    int screenHeight = 2340;
    int myCrosshairX = screenWidth / 2;
    int myCrosshairY = screenHeight / 2;

    // 2. CÁLCULO DE DISTÂNCIA
    float dist = std::sqrt(std::pow(enemy.x - myCrosshairX, 2) + std::pow(enemy.y - myCrosshairY, 2));
    
    if (dist > 1000) { // Se estiver muito longe, não mira (opcional)
        LOGI("Alvo muito longe.");
        return;
    }

    LOGI("Mirando em: %d, %d | Distância: %.2f", enemy.x, enemy.y, dist);

    // 3. EXECUÇÃO DO AIM
    // Passo 1: Mover o dedo suavemente até o alvo
    smoothMoveToTarget(env, context, myCrosshairX, myCrosshairY, enemy.x, enemy.y, 6);
    
    // Passo 2: Dar um tap rápido para atirar/mudar de arma
    sendTouchNative(env, context, 0, enemy.x, enemy.y); // DOWN
    usleep(50000); // Segura o toque por 50ms
    sendTouchNative(env, context, 1, enemy.x, enemy.y); // UP
}