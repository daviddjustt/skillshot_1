#include <iostream>
#include <fstream>// Para std::ofstream (escrever arquivos)
#include <string>
#include <vector>
#include <filesystem> // Requer C++17
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>

// Define o namespace para facilitar
namespace fs = std::filesystem;

/**
 * @brief Encontra o centro do alvo usando a Transformada de Hough para Círculos.
 * * ATENÇÃO: A detecção é feita na imagem GRAY_RESIZED. O centro é então ESCALADO de volta
 * para as coordenadas da imagem ORIGINAL (OriginalImage).
 * * @param gray_resized Imagem em escala de cinza, JÁ REDIMENSIONADA e com blur.
 * @param originalImage Imagem original em BGR (usada para calcular o fator de escala de volta).
 * @return O ponto central (x, y) do círculo principal detectado nas coordenadas da imagem ORIGINAL.
 */
cv::Point findTargetCenter(const cv::Mat& gray_resized, const cv::Mat& originalImage) {
    std::vector<cv::Vec3f> circles;
    
    // Dimensões da imagem de entrada (que é a imagem REDIMENSIONADA)
    int H = gray_resized.rows;
    int W = gray_resized.cols;
    
    // --- Parâmetros CRÍTICOS usados ---
    double dp = 1;
    // minDist deve ser adaptado à nova resolução
    double minDist = H / 8;         
    double param1 = 150;            // Limiar superior do Canny (alto)
    double param2 = 30;             // Limiar do acumulador (menor = mais círculos)
    int minRadius = 0;
    int maxRadius = 0;
    // ---------------------------------

    std::cout << "[DEBUG]   findTargetCenter: Executando HoughCircles na imagem " << W << "x" << H;
    std::cout << " com P1=" << param1 << ", P2=" << param2 << ", DistMin=" << minDist << std::endl;

    // cv::HoughCircles(imagem, saida, metodo, dp, distMin, param1, param2, minRadius, maxRadius)
    cv::HoughCircles(gray_resized, circles, cv::HOUGH_GRADIENT, dp, minDist, param1, param2, minRadius, maxRadius);

    if (!circles.empty()) {
        std::cout << "[DEBUG]   findTargetCenter: " << circles.size() << " circulo(s) detectado(s) com sucesso na imagem reduzida.\n";
        
        // 1. Coordenadas do centro na imagem REDUZIDA
        cv::Point center_resized(cvRound(circles[0][0]), cvRound(circles[0][1]));

        // 2. Escalar o centro de volta para as coordenadas ORIGINAIS
        double original_width = originalImage.cols;
        double resized_width = W;
        double scale = original_width / resized_width; // Fator de escala
        
        int final_x = cvRound(center_resized.x * scale);
        int final_y = cvRound(center_resized.y * scale);
        
        std::cout << "[DEBUG]   Coordenadas finais (ORIGINAL): (" << final_x << ", " << final_y << ")\n";
        return cv::Point(final_x, final_y);
    } else {
        // Fallback: se nenhum círculo for achado, usa o centro da imagem ORIGINAL
        
        // --- Mensagem de Erro/Aviso DETALHADA ---
        std::cerr << "[AVISO]   findTargetCenter: Nenhum circulo detectado.\n";
        std::cerr << "[AVISO]   Causa provavel: Ajuste os parametros CRITICOS (param1=" << param1 << ", param2=" << param2 << ").\n";
        std::cerr << "[AVISO]   Usando o centro da imagem ORIGINAL (" << originalImage.cols / 2 << ", " << originalImage.rows / 2 << ") como fallback.\n";
        // ------------------------------------------

        return cv::Point(originalImage.cols / 2, originalImage.rows / 2);
    }
}

/**
 * @brief Encontra os centros dos buracos de tiro usando segmentação por cor.
 * @param hsvImage Imagem no formato HSV.
 * @return Um vetor de pontos (x, y) para o centro de cada tiro.
 */
std::vector<cv::Point> findShots(const cv::Mat& hsvImage) {
    cv::Mat shotMask;

    // --- PARÂMETRO CRÍTICO ---
    // Defina o range de cor (HSV) dos buracos de tiro. (Escuros)
    cv::Scalar lower_dark(0, 0, 0);
    cv::Scalar upper_dark(180, 255, 60);
    
    cv::inRange(hsvImage, lower_dark, upper_dark, shotMask);

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(shotMask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    std::vector<cv::Point> shotCenters;
    for (const auto& contour : contours) {
        // Ignorar contornos muito pequenos (ruído)
        double area = cv::contourArea(contour);
        if (area < 20) { // Ajuste esta área mínima
            continue;
        }

        // Calcular o centroide (centro do tiro)
        cv::Moments m = cv::moments(contour);
        if (m.m00 > 0) {
            cv::Point center = cv::Point(static_cast<int>(m.m10 / m.m00), static_cast<int>(m.m01 / m.m00));
            shotCenters.push_back(center);
        }
    }
    return shotCenters;
}

/**
 * @brief Cria o mapa de distância L1 (Manhattan) a partir do centro.
 */
cv::Mat createDistanceMapL1(cv::Size size, cv::Point center) {
    // 1. Crie uma imagem preta, exceto pelo centro
    cv::Mat mapInput = cv::Mat::ones(size, CV_8U) * 255;
    
    // Verifique se o centro está dentro dos limites
    if (center.x >= 0 && center.x < size.width && center.y >= 0 && center.y < size.height) {
        mapInput.at<uchar>(center) = 0; // Ponto de partida = 0
    } else {
        std::cerr << "[ERRO] Erro: Ponto central (" << center.x << ", " << center.y << ") fora dos limites da imagem ORIGINAL.\n";
        mapInput.at<uchar>(size.height/2, size.width/2) = 0; // Fallback
    }

    cv::Mat distMap;
    // 2. Calcule a Transformada de Distância (L1 / Distância de Manhattan)
    cv::distanceTransform(mapInput, distMap, cv::DIST_L1, 3);
    
    return distMap; // O tipo de saída é CV_32F (float)
}

int main() {
    // --- Configuração ---
    std::string directory_path = "./alvos"; // Diretório com as imagens
    std::string output_file_path = "./resultados_alvos.txt";
    const int MAX_WIDTH = 800;             // Largura máxima para redimensionamento
    // --------------------

    std::cout << "--------------------------------------------------\n";
    std::cout << "[DEBUG] INICIANDO EXECUCAO DO PROGRAMA.\n";
    std::cout << "[INFO] Largura maxima para processamento (HoughCircles): " << MAX_WIDTH << " pixels.\n";
    std::cout << "--------------------------------------------------\n";

    // 1. Verificação do Arquivo de Saída
    std::cout << "[DEBUG] Tentando abrir o arquivo de saida: " << output_file_path << std::endl;
    std::ofstream output_file(output_file_path);
    
    if (!output_file.is_open()) {
        std::cerr << "[FATAL] Erro: Nao foi possivel criar/abrir o arquivo de saida: " << output_file_path << std::endl;
        std::cerr << "[FATAL] Verifique as permissoes de escrita no diretorio atual.\n";
        return -1;
    }
    std::cout << "[DEBUG] Arquivo de saida criado com sucesso.\n";

    // 2. Verificação do Diretório de Imagens
    std::cout << "[DEBUG] Tentando acessar o diretorio de entrada: " << directory_path << std::endl;
    if (!fs::exists(directory_path)) {
        std::cerr << "[FATAL] Erro: O diretorio de imagens NAO existe: " << directory_path << std::endl;
        output_file << "Erro: Diretorio de imagens NAO existe.\n";
        return -1;
    }
    std::cout << "[DEBUG] Diretorio de entrada encontrado.\n";

    std::cout << "\n--------------------------------------------------\n";
    std::cout << "Iniciando Loop de Processamento de Imagens...\n";
    std::cout << "--------------------------------------------------\n";

    // Loop principal: Itera sobre todos os arquivos no diretório
    try {
        for (const auto& entry : fs::directory_iterator(directory_path)) {
            const auto& path = entry.path();
            std::string filename = path.filename().string();
            std::string ext = path.extension().string();

            // 3. Filtro de Extensão
            if (!(ext == ".jpg" || ext == ".jpeg" || ext == ".png" || ext == ".bmp")) {
                std::cout << "[INFO] Ignorando arquivo (extensao invalida): " << filename << std::endl;
                continue;
            }

            std::cout << "\n[PROCESS] >>> INICIANDO ARQUIVO: " << path.string() << std::endl;
            output_file << "========================================\n";
            output_file << "Arquivo: " << filename << "\n";

            // 4. Carregamento da Imagem
            std::cout << "[DEBUG]   Tentando carregar imagem com cv::imread()...\n";
            cv::Mat image = cv::imread(path.string());
            
            if (image.empty()) {
                std::cerr << "[ERRO]    Nao foi possivel carregar a imagem. Pode estar corrompida ou o path esta incorreto.\n";
                output_file << "Erro: Nao foi possivel carregar a imagem.\n\n";
                continue;
            }
            std::cout << "[DEBUG]   Imagem carregada com dimensoes: " << image.cols << "x" << image.rows << std::endl;

            // 5. Pré-processamento e Redimensionamento (ACELERAÇÃO)
            std::cout << "[DEBUG]   Iniciando pre-processamento (GRAY, HSV, BLUR) e redimensionamento.\n";
            
            cv::Mat gray_original, hsv_original;
            cv::cvtColor(image, gray_original, cv::COLOR_BGR2GRAY);
            cv::cvtColor(image, hsv_original, cv::COLOR_BGR2HSV);

            cv::Mat gray_for_hough; // Imagem em cinza e redimensionada para Hough
            
            if (image.cols > MAX_WIDTH) {
                double scale_factor = (double)MAX_WIDTH / image.cols;
                cv::Mat temp_resized;
                cv::resize(gray_original, temp_resized, cv::Size(), scale_factor, scale_factor, cv::INTER_AREA);
                gray_for_hough = temp_resized; // Atribui a imagem redimensionada
                // std::cout << "[DEBUG]   Imagem REDIMENSIONADA para: " << gray_for_hough.cols << "x" << gray_for_hough.rows << " (Aceleracao Hough)\n";
            } else {
                gray_for_hough = gray_original.clone(); // Usa a original se for pequena
            }
            
            // Aplica Blur SOMENTE na imagem que será usada no Hough
            cv::Mat blurred_for_hough;
            cv::GaussianBlur(gray_for_hough, blurred_for_hough, cv::Size(9, 9), 2, 2); 

            // 6. Detecção de Borda (Canny) - Opcional, mas útil para Hough
            // **Pode-se usar a imagem blurred_for_hough diretamente no Hough**
            // cv::Mat edges;
            // cv::Canny(blurred_for_hough, edges, 50, 150);
            
            // 7. Achar o Centro do Alvo
            std::cout << "[DEBUG]   Chamando findTargetCenter()...\n";
            // Passa a imagem REDIMENSIONADA/BLURRED para o Hough
            cv::Point center = findTargetCenter(blurred_for_hough, image);
            
            std::cout << "[DEBUG]   Centro do Alvo encontrado: (" << center.x << ", " << center.y << ") (Coords ORIGINAIS)\n";
            output_file << "Centro do Alvo: (" << center.x << ", " << center.y << ")\n";

            // 8. Criar Mapa de Distância
            std::cout << "[DEBUG]   Criando Mapa de Distancia (L1) nas dimensoes ORIGINAIS...\n";
            // Usa as dimensões ORIGINAIS da imagem
            cv::Mat distMap = createDistanceMapL1(image.size(), center);

            // 9. Achar os Tiros
            std::cout << "[DEBUG]   Chamando findShots() para deteccao de tiros na imagem ORIGINAL (HSV)...\n";
            // Usa a imagem HSV ORIGINAL
            std::vector<cv::Point> shotCenters = findShots(hsv_original);

            // 10. Calcular Distâncias
            output_file << "Tiros Encontrados: " << shotCenters.size() << "\n";
            std::cout << "[DEBUG]   Tiros encontrados: " << shotCenters.size() << ". Calculando distancias...\n";

            int shot_id = 1;
            for (const auto& shot_center : shotCenters) {
                // Acessar distMap.at de forma segura
                if (shot_center.x >= 0 && shot_center.x < distMap.cols &&
                    shot_center.y >= 0 && shot_center.y < distMap.rows) {
                    
                    float distance = distMap.at<float>(shot_center);
                    
                    output_file << "  - Tiro ID " << shot_id++
                                << ": Coordenada (" << shot_center.x << ", " << shot_center.y << ")"
                                << ", Distancia (pixels L1): " << distance << "\n";
                    std::cout << "[DEBUG]   - Tiro " << shot_id - 1 << " calculado: Distancia L1=" << distance << std::endl;
                } else {
                    std::cerr << "[ERRO]    Coordenada do tiro fora dos limites da imagem! (" 
                              << shot_center.x << ", " << shot_center.y << ")\n";
                    output_file << "  - Tiro ID " << shot_id++ << ": ERRO (Fora dos limites da imagem)\n";
                }
            }
            output_file << "\n"; // Espaço para o próximo arquivo
        }
    } catch (const fs::filesystem_error& e) {
        std::cerr << "[FATAL] Erro de sistema de arquivos durante a iteracao: " << e.what() << std::endl;
        output_file << "Erro FATAL de sistema de arquivos: " << e.what() << "\n";
        output_file.close();
        return -1;
    }
    

    // 11. Finalização
    output_file.close();
    std::cout << "\n--------------------------------------------------\n";
    std::cout << "[DEBUG] Processamento concluido!\n";
    std::cout << "Resultados salvos em: " << output_file_path << std::endl;
    std::cout << "--------------------------------------------------\n";
    return 0;
}