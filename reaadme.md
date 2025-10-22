# README: Processador de Alvos de Tiro (Target Processor)

## Visão Geral do Projeto

Este programa em C++ é projetado para automatizar a análise de alvos de tiro a partir de imagens digitais. Ele realiza duas tarefas principais:

1.**Detecção do Centro do Alvo (Círculo Principal):** Utiliza a Transformada de Hough para Círculos em uma versão **redimensionada** da imagem para garantir alta performance.

2.**Detecção de Tiros (Buracos Escuros):** Utiliza segmentação por cor (HSV) e detecção de contornos para identificar os buracos de tiro.

3.**Cálculo da Pontuação (Distância L1):** Calcula a distância de cada tiro em relação ao centro detectado usando a Transformada de Distância L1 (Manhattan) nas coordenadas originais da imagem.

Os resultados (coordenadas do centro e distâncias dos tiros) são salvos em um arquivo de texto.

## Fluxo de Processamento do Programa

O programa itera sobre todas as imagens (`.jpg`, `.png`, etc.) no diretório `./alvos` e realiza os seguintes passos para cada imagem:

1.**Carregamento e Pré-processamento:** Carrega a imagem e a converte para escala de cinza (`GRAY`) e HSV.
2.**Aceleração Crítica (Redimensionamento):** Se a largura da imagem for maior que `MAX_WIDTH` (configurado como **800 pixels**), a imagem em escala de cinza é redimensionada. Esta é a chave para o desempenho do algoritmo de detecção de círculos.
3.**Detecção do Centro do Alvo:** A função `findTargetCenter` executa a Transformada de Hough na imagem **reduzida e desfocada**.
4.**Escala de Coordenadas:** O centro detectado é escalado de volta para as coordenadas **originais** da imagem.
5.**Mapa de Distância:** Um mapa de distância L1 é criado usando as dimensões originais e o centro escalado.
6.**Detecção de Tiros:** A função `findShots` usa a imagem **original em HSV** para segmentar e localizar os centroides dos buracos de tiro.
7.**Cálculo de Distância:** A distância L1 para cada tiro é lida do Mapa de Distância.
8.**Saída:** Todos os dados são registrados no console e salvos em `./resultados_alvos.txt`.

## Dependências

Este projeto requer as seguintes ferramentas:

1.**Compilador C++17:** Necessário para usar a biblioteca `<filesystem>`. (Ex: GCC, Clang, MSVC).
2.**OpenCV (Biblioteca de Visão Computacional):** As bibliotecas e arquivos de cabeçalho do OpenCV são essenciais.
3.**Configuração de Ambiente (Windows):** Um ambiente de desenvolvimento configurado para C++ (como Visual Studio com MSVC, ou MinGW/MSYS2 com GCC/g++).

## Guia de Instalação e Execução (Windows)

Assumimos que você já tem o ambiente C++ configurado. Se você usa o **Vcpkg**, o processo é mais simples.

### Passo 1: Estrutura do Projeto

Crie a seguinte estrutura de diretórios:

```
/target/
|-- process_targets.cpp     // O arquivo de código fonte
|-- build/
|--- debug/
|---- process_targets.exe
|---- alvos/                 // Diretório OBRIGATÓRIO para as imagens de entrada
|   |-- imagem1.jpg
|   |-- imagem2.png
|--- resultados_alvos.txt   // Arquivo de saída (será criado pelo programa)
```

### Passo 2: Compilação (Usando g++ com pkg-config)

Se você estiver usando um ambiente de linha de comando no Windows (como MinGW, MSYS2, ou WSL), você pode compilar usando `g++` e a ferramenta `pkg-config` (assumindo que o OpenCV foi instalado via Vcpkg ou de forma nativa e o `pkg-config` está configurado).

1.**Abra o Terminal** (MSYS2 MinGW, Git Bash, etc.) no diretório do projeto.

2.**Comando de Compilação:**

    ``` bash
        g++ process_targets.cpp -o process_targets.exe $(pkg-config --cflags --libs opencv4) -std=c++17
        ```

        * `pkg-config --cflags --libs opencv4`: Insere os *flags* do compilador (`-I` para inclusão) e os *flags* do linker (`-L` para bibliotecas e `-l` para nomes de bibliotecas) do OpenCV.
        * `-std=c++17`: Ativa o suporte ao C++17, necessário para `<filesystem>`.
    ```

### Passo 3: Compilação (Método Manual no Windows/Visual Studio)

Se você não tem `pkg-config` ou está usando o Compilador da Microsoft (MSVC) através do Visual Studio ou do `cl.exe`, você deve adicionar as bibliotecas e diretórios do OpenCV manualmente.

1.**Localize as Pastas:** Encontre as pastas `include` e `lib` do seu OpenCV (ex: `C:\opencv\build\x64\vc16\lib`).

2.**Comando de Compilação (`cl.exe` - Exemplo Conceitual):**

    ``` bash
    # Exemplo: Adapte os caminhos do -I e .lib para sua instalação
    cl process_targets.cpp /EHsc /std:c++17 /I"C:\caminho\para\opencv\include" /link /LIBPATH:"C:\caminho\para\opencv\lib" opencv_world4XX.lib
    ```

### Passo 4: Execução

1.**Certifique-se de que as DLLs estão acessíveis:**

      * Copie as DLLs de runtime do OpenCV (ex: `opencv_world4xx.dll`) para a pasta onde está `process_targets.exe`, **ou**
      * Adicione o caminho para a pasta `bin` do OpenCV à sua variável de ambiente `PATH`.

2.**Execute o programa:**

    ```bash
    .\process_targets.exe
    ```

## Saída dos Resultados

Ao finalizar, todos os resultados estarão no arquivo:

**`./resultados_alvos.txt`**

O arquivo conterá os dados brutos, incluindo o centro do alvo (coordenadas $X, Y$) e as coordenadas e distâncias L1 (em pixels) de cada tiro detectado.

Comandos :
cd C:\
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg

.\bootstrap-vcpkg.bat

.\vcpkg install opencv
C:\vcpkg\installed\x64-windows\include\opencv4

.\vcpkg integrate install

Você precisa adicionar o caminho da pasta onde o cmake.exe está instalado

Dentro de debug executar : cmake .. -DCMAKE_TOOLCHAIN_FILE="C:/vcpkg/scripts/buildsystems/vcpkg.cmake" -DCMAKE_PREFIX_PATH="C:/vcpkg/installed/x64-windows"
C:\Users\david\Desktop\Target\build\Debug\process_targets.exe -> Compilar

Selecione CMake: Select a Kit.

Escolha o kit de ferramentas do Visual Studio que você usou na linha de comando (Visual Studio 2019 Build Tools)