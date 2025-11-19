#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "raylib.h"

// ESTRUTURAS DE DADOS
typedef struct alerta {
    int idUsuario;     //codigo usuario
    char br[10];       // Código da rodovia
    char tipo;         // Tipo do alerta (A-F)
    float km;          // Km consolidado
    int upvotes;       // Número de alertas agrupados
    long int timeStamp; //tempo
    struct alerta *prox;
} Alerta;

typedef struct resumo {
    char br[10];
    char tipo;
    int qtd;
    struct resumo *prox;
} Resumo;


float agrupar_km(float km) {
    int parte_inteira = (int)km;
    float decimal = km - parte_inteira;
    if (decimal < 0.5f)
        return parte_inteira;
    else
        return parte_inteira + 0.5f;
}
void inserir_ou_incrementar(Alerta **lista, const char *br, char tipo, float km);
void salvar_dados(Alerta *lista);
Alerta* carregar_dados();
void processar_csv(Alerta **lista, const char *nome_arquivo);
void desenhar_alertas(Alerta *lista, const char *br, float kmInicio, float kmFim, int largura, int altura);
void mostrar_relatorio_visual(Alerta *lista);
void relatorio_alertas_por_tipo(Alerta *lista);
void relatorio_por_trecho(Alerta *lista, const char *br, float kmInicio, float kmFim);
void adicionar_resumo(Resumo **res, const char *br, char tipo, int qtd);

int main() {
    Alerta *lista = carregar_dados();
    int opcao;
    char arquivo[100], br[10];
    float ini, fim;

    do {
        printf("\n=== MENU ===\n");
        printf("1. Processar arquivo CSV\n");
        printf("2. Mostrar relatorio coloridinho de uma br\n");
        printf("3. Mostrar relatorio feio de uma br\n");
        printf("4. Mostrar relatorio com os upvotes de cada br\n");
        printf("0. Sair\n");
        printf("Escolha: ");
        if (scanf("%d", &opcao) != 1) {
            printf("Entrada invalida.\n");
            while (getchar() != '\n');
            continue;
        }

        switch (opcao) {
            case 1:
                printf("Nome do arquivo CSV: ");
                scanf("%s", arquivo);
                processar_csv(&lista, arquivo);
                salvar_dados(lista);
                lista = carregar_dados();
                break;

            case 2:
                if (lista == NULL) printf("erro ao carregar dados");
                else mostrar_relatorio_visual(lista);
                break;
            case 3:
                printf("Informe o código da BR: ");
                scanf("%s", br);
                printf("Informe o km inicial e final: ");
                if (scanf("%f %f", &ini, &fim) != 2) {
                    printf("Entrada inválida.\n");
                    while (getchar() != '\n');
                    break;
                }
                relatorio_por_trecho(lista, br, ini, fim);
                break;
            case 4:
                if(lista == NULL) printf("erro ao carregar dados");
                else relatorio_alertas_por_tipo(lista);
                break;
            case 0:
                salvar_dados(lista);
                printf("Saindo...\n");
                break;

            default:
                printf("Opcao invalida!\n");
        }

    } while (opcao != 0);

    // Liberar memória
    while (lista) {
        Alerta *tmp = lista;
        lista = lista->prox;
        free(tmp);
    }

    return 0;
}

//contagem de upvotes
void inserir_ou_incrementar(Alerta **lista, const char *br, char tipo, float km) {
    for (Alerta *p = *lista; p != NULL; p = p->prox) {
        if (strcmp(p->br, br) == 0 && p->tipo == tipo && p->km == km) {
            p->upvotes++;
            return;
        }
    }

    Alerta *novo = malloc(sizeof(Alerta));
    strcpy(novo->br, br);
    novo->tipo = tipo;
    novo->km = km;
    novo->upvotes = 1;
    novo->prox = *lista;
    *lista = novo;
}


// SALVANDO DADOS NO HD **ou ssd no caso da minha máquina -__-
void salvar_dados(Alerta *lista) {
    FILE *f = fopen("alertas_otimizados.csv", "w");
    if (!f) {
        printf("Erro ao salvar dados!\n");
        return;
    }
    fprintf(f, "idUsuario;timestamp;br;km;tipoAlerta;upvotes\n");
    for (Alerta *p = lista; p != NULL; p = p->prox){
        fprintf(f, "%d;%ld;%s;%.1f;%c;%d\n",p->idUsuario, p->timeStamp, p->br, p->km, p->tipo, p->upvotes);
    }
    fclose(f);
}
// CARREGANDO DADOS NA RAM
Alerta* carregar_dados() {
    FILE *f = fopen("alertas_otimizados.csv", "r");
    if (!f) {
        printf("Nenhum dado consolidado encontrado.\n");
        return NULL;
    }

    Alerta *lista = NULL;
    char linha[256];

    fgets(linha, sizeof(linha), f);

    while (fgets(linha, sizeof(linha), f)) {
        Alerta *novo = malloc(sizeof(Alerta));
        if (sscanf(linha, "%d;%ld;%[^;];%f;%c;%d",
                   &novo->idUsuario, &novo->timeStamp, novo->br,
                   &novo->km, &novo->tipo, &novo->upvotes) == 6) {
            novo->prox = lista;
            lista = novo;
        } else {
            free(novo);
        }
    }
    fclose(f);
    printf("Dados carregados com sucesso.\n");
    return lista;
}


// PROCESSAMENTO DE CSV
void processar_csv(Alerta **lista, const char *nome_arquivo) {
    FILE *f = fopen(nome_arquivo, "r");
    if (!f) {
        printf("Erro ao abrir o arquivo CSV '%s'!\n", nome_arquivo);
        return;
    }

    char linha[256];
    fgets(linha, sizeof(linha), f); // cabeçalho

    while (fgets(linha, sizeof(linha), f)) {
        int idUsuario;
        long timestamp;
        char br[10];
        float km;
        char tipo;

        if (sscanf(linha, "%d;%ld;%[^;];%f;%c", &idUsuario, &timestamp, br, &km, &tipo) == 5) {
            printf("%s",linha);
            float km_norm = agrupar_km(km);
            inserir_ou_incrementar(lista, br, tipo, km_norm);
        }
    }

    fclose(f);
    printf("Arquivo '%s' processado com sucesso!\n", nome_arquivo);
}


// AUXILIAR
void adicionar_resumo(Resumo **res, const char *br, char tipo, int qtd) {
    for (Resumo *r = *res; r != NULL; r = r->prox) {
        if (strcmp(r->br, br) == 0 && r->tipo == tipo) {
            r->qtd += qtd;
            return;
        }
    }

    Resumo *novo = malloc(sizeof(Resumo));
    strcpy(novo->br, br);
    novo->tipo = tipo;
    novo->qtd = qtd;
    novo->prox = *res;
    *res = novo;
}

//RELATÓRIOS

void relatorio_por_trecho(Alerta *lista, const char *br, float kmInicio, float kmFim) {
    FILE *f = fopen("alertas_por_br.csv", "w");
    if (!f) {
        printf("Erro ao gerar relatório!\n");
        return;
    }

    fprintf(f, "br;km;tipoAlerta;upvotes\n");
    printf("br;km;tipoAlerta;upvotes\n");
    for (Alerta *p = lista; p != NULL; p = p->prox) {
        if (strcmp(p->br, br) == 0 && p->km >= kmInicio && p->km <= kmFim) {
            fprintf(f, "%s;%.1f;%c;%d\n", p->br, p->km, p->tipo, p->upvotes);
            printf("%s;%.1f;%c;%d\n", p->br, p->km, p->tipo, p->upvotes);
        }
    }

    fclose(f);
    printf("Relatório 'alertas_por_br.csv' gerado com sucesso!\n");
}

void relatorio_alertas_por_tipo(Alerta *lista) {
    FILE *f = fopen("alertas_br_todas.csv", "w");
    if (!f) {
        printf("Erro ao gerar relatório!\n");
        return;
    }

    Resumo *resumos = NULL;

    for (Alerta *p = lista; p != NULL; p = p->prox)
        adicionar_resumo(&resumos, p->br, p->tipo, p->upvotes);

    fprintf(f, "br;tipoAlerta;quantidade\n");
    for (Resumo *r = resumos; r != NULL; r = r->prox){
        fprintf(f, "%s;%c;%d\n", r->br, r->tipo, r->qtd);
        printf("%s;%c;%d\n", r->br, r->tipo, r->qtd);
    }
    fclose(f);
    printf("Relatório 'alertas_br_todas.csv' gerado com sucesso!\n");

    // liberar memória
    while (resumos) {
        Resumo *tmp = resumos;
        resumos = resumos->prox;
        free(tmp);
    }
}

void desenhar_alertas(Alerta *lista, const char *br, float kmInicio, float kmFim, int largura, int altura) {
    // --- Linha da BR ---
    DrawLine(50, altura / 2, largura - 50, altura / 2, BLACK);

    float escala = (largura - 100) / (kmFim - kmInicio);

    // --- Escala de km (marcas ao longo da linha) ---
    float intervalo = 10.0f; // altera aqui o espaçamento da escala
    for (float km = kmInicio; km <= kmFim; km += intervalo) {
        float x = 50 + (km - kmInicio) * escala;
        DrawLine(x, altura / 2 - 5, x, altura / 2 + 5, DARKGRAY);
    }
    char texto_km[70];
        snprintf(texto_km, sizeof(texto_km), "obs: cada tracinho valem 10 quilometros, perdao por ser fuleiro -_-");
        DrawText(texto_km, 40, altura / 8 + 15, 14, DARKGRAY);


    // --- Desenhar alertas ---
    for (Alerta *p = lista; p != NULL; p = p->prox) {
        if (strcmp(p->br, br) == 0 && p->km >= kmInicio && p->km <= kmFim) {
            float x = 50 + (p->km - kmInicio) * escala;
            float y = altura / 2;

            Color cor = RED;
            if (p->tipo == 'B') cor = ORANGE;
            else if (p->tipo == 'C') cor = YELLOW;
            else if (p->tipo == 'D') cor = BLUE;
            else if (p->tipo == 'E') cor = PURPLE;
            else if (p->tipo == 'F') cor = DARKGRAY;

            DrawCircle(x, y, 6, cor);
        }
    }

    // --- Extremidades ---
    char km_texto[32];
    snprintf(km_texto, sizeof(km_texto), "Km %.1f", kmInicio);
    DrawText(km_texto, 45, altura / 2 + 35, 16, GRAY);

    snprintf(km_texto, sizeof(km_texto), "Km %.1f", kmFim);
    DrawText(km_texto, largura - 130, altura / 2 + 35, 16, GRAY);

    // --- Legenda horizontal (rodapé) ---
    int base_y = altura - 50;
    int start_x = 60;
    int espacamento = 90;

    DrawText("Legenda:", start_x, base_y - 10, 18, BLACK);
    start_x += 110;

    DrawCircle(start_x, base_y, 6, RED);
    DrawText("A", start_x + 15, base_y - 8, 16, BLACK);

    DrawCircle(start_x + espacamento, base_y, 6, ORANGE);
    DrawText("B", start_x + espacamento + 15, base_y - 8, 16, BLACK);

    DrawCircle(start_x + espacamento * 2, base_y, 6, YELLOW);
    DrawText("C", start_x + espacamento * 2 + 15, base_y - 8, 16, BLACK);

    DrawCircle(start_x + espacamento * 3, base_y, 6, BLUE);
    DrawText("D", start_x + espacamento * 3 + 15, base_y - 8, 16, BLACK);

    DrawCircle(start_x + espacamento * 4, base_y, 6, PURPLE);
    DrawText("E", start_x + espacamento * 4 + 15, base_y - 8, 16, BLACK);

    DrawCircle(start_x + espacamento * 5, base_y, 6, DARKGRAY);
    DrawText("F", start_x + espacamento * 5 + 15, base_y - 8, 16, BLACK);
}


// === FUNÇÃO PARA ABRIR A INTERFACE GRÁFICA ===
void mostrar_relatorio_visual(Alerta *lista) {
    if (!lista) {
        printf("Nao ha alertas carregados!\n");
        return;
    }

    char br[10];
    float ini, fim;
    printf("Informe o codigo da BR (ex: BR-101): ");
    scanf("%s", br);
    printf("Informe o km inicial e final: ");
    scanf("%f %f", &ini, &fim);

    const int largura = 1000;
    const int altura = 600;

    InitWindow(largura, altura, "Relatorio Visual de Alertas");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);

        desenhar_alertas(lista, br, ini, fim, largura, altura);

        DrawText("Pressione ESC para sair", 20, altura - 40, 20, GRAY);
        EndDrawing();
    }

    CloseWindow();
}
