import cv2
import os
import serial
import time

# --------------------------------------------------
# CONFIGURACOES
# --------------------------------------------------
print("Em que porta o arduino está? (Escreva no formato: COM3)")
PORTA_ARDUINO = input()
BAUD_RATE = 115200

# Pasta onde as fotografias serao salvas
caminho_imagens = r"C:\Teste_da_concha"

# Indice da camera USB
INDICE_CAMERA = 1

# Tempo para estabilizacao da imagem
TEMPO_ESTABILIZACAO = 0.4

# --------------------------------------------------
# CRIA A PASTA
# --------------------------------------------------

os.makedirs(caminho_imagens, exist_ok=True)

# --------------------------------------------------
# ABRE A CAMERA
# --------------------------------------------------

camera = cv2.VideoCapture(INDICE_CAMERA)

if not camera.isOpened():

    print("ERRO: Nao foi possivel abrir a camera.")

    exit()

# --------------------------------------------------
# CONECTA AO ARDUINO
# --------------------------------------------------

try:

    arduino = serial.Serial(
        PORTA_ARDUINO,
        BAUD_RATE,
        timeout=0.05
    )

    # Aguarda o Arduino reiniciar
    time.sleep(2)

    arduino.reset_input_buffer()

    print("\n=== SISTEMA DE FOTOGRAMETRIA ===")

    print("Arduino conectado!")

    print(f"Fotos serao salvas em: {caminho_imagens}")

except serial.SerialException as erro:

    print("ERRO AO CONECTAR AO ARDUINO:")
    print(erro)

    camera.release()

    exit()

# --------------------------------------------------
# RECEBE OS PARAMETROS
# --------------------------------------------------

print("\nInforme os parametros do movimento.")

print("Formato: micropassos,repeticoes,direcao(1=sobe, 0=desce)")

comando = input("\nComando: ").strip()

try:

    partes = comando.split(",")

    if len(partes) != 3:
        raise ValueError

    micropassos = int(partes[0])
    repeticoes = int(partes[1])
    direcao = int(partes[2])

    if micropassos <= 0 or repeticoes <= 0:
        raise ValueError

    if direcao not in [-1, 1]:
        raise ValueError

except ValueError:

    print("ERRO: Comando invalido.")

    camera.release()
    arduino.close()

    exit()

# --------------------------------------------------
# ENVIA O COMANDO AO ARDUINO
# --------------------------------------------------

arduino.write((comando + "\n").encode("utf-8"))

print("\nComando enviado ao Arduino!")

print("Iniciando aquisicao automatica...\n")

contador = 1

ciclo_finalizado = False

# --------------------------------------------------
# FUNCAO PARA TIRAR E SALVAR UMA FOTO
# --------------------------------------------------

def tirar_foto():

    global contador

    # Aguarda estabilizacao
    time.sleep(TEMPO_ESTABILIZACAO)

    # Captura imagem
    sucesso_captura, frame = camera.read()

    if not sucesso_captura or frame is None or frame.size == 0:

        print("ERRO: Nao foi possivel capturar a imagem.")

        return False

    # Nome sequencial
    nome_arquivo = f"concha2_{contador:03d}.jpg"

    caminho_completo = os.path.join(
        caminho_imagens,
        nome_arquivo
    )

    # Salva imagem
    sucesso_salvamento = cv2.imwrite(
        caminho_completo,
        frame
    )

    if sucesso_salvamento:

        print(f"FOTO {contador} SALVA: {nome_arquivo}")

        contador += 1

        return True

    else:

        print("ERRO: Nao foi possivel salvar a fotografia.")

        return False

# --------------------------------------------------
# LOOP PRINCIPAL
# --------------------------------------------------

try:

    while True:

        # Captura imagem para visualizacao
        ret, frame = camera.read()

        if not ret:

            print("ERRO: Falha na leitura da camera.")

            break

        cv2.imshow(
            "Microscopio - Aquisicao Automatica",
            frame
        )

        # Verifica mensagens do Arduino
        if arduino.in_waiting > 0:

            mensagem = arduino.readline().decode(
                "utf-8",
                errors="ignore"
            ).strip()

            if mensagem:

                print("ARDUINO:", mensagem)

            # --------------------------------------
            # MOTOR PAROU: TIRAR FOTOGRAFIA
            # --------------------------------------

            if mensagem == "FOTO":

                print("\nMotor parado. Tirando fotografia...")

                sucesso = tirar_foto()

                if sucesso:

                    # Confirma que a foto foi salva
                    arduino.write(b"OK\n")

                    print("Confirmacao enviada ao Arduino.")

                else:

                    print("Fotografia nao confirmada.")
                    print("Arduino permanecera aguardando.")

            # --------------------------------------
            # CICLO TERMINOU
            # --------------------------------------

            elif mensagem == "CICLO_FINALIZADO":

                ciclo_finalizado = True

                print("\n================================")
                print("AQUISICAO FINALIZADA!")
                print(f"Total de fotos: {contador - 1}")
                print(f"Pasta: {caminho_imagens}")
                print("================================")

        # Verifica teclado
        tecla = cv2.waitKey(1) & 0xFF

        if tecla == ord('q'):

            if ciclo_finalizado:

                print("Encerrando o programa.")

                break

            else:

                print("Aquisicao em andamento.")
                print("Aguarde a finalizacao antes de sair.")

finally:

    camera.release()

    arduino.close()

    cv2.destroyAllWindows()

    print("\nCamera e comunicacao Serial encerradas.")
