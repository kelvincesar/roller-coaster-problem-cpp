#include <iostream>
#include <thread>
#include <chrono>
#include <mutex>
#include <condition_variable>

/*
Problema da Montanha-russa

Suppose there are n passenger threads and a car thread. 

The passengers repeatedly wait to take rides in the car, which can 
hold C passengers, where C < n.

The car can go around the tracks only when it is full.
Here are some additional details:
• Passengers should invoke board and unboard.
• The car should invoke load, run and unload.
• Passengers cannot board until the car has invoked load.
• The car cannot depart until C passengers have boarded.
• Passengers cannot unboard until the car has invoked
unload.

Resolva esse problema para m carros, sendo que m*C < n.
Considere que:
• C > 0
• n >= C+1
• m > 0 e m < 6



*/


bool validate_user_input(int C, int n, int m) {
    if (!(C > 0)) {
        std::cout << "Erro: A capacidade máxima de passageiros dos carros deve ser maior que 0.\n";
        return false;
    }
    
    if (!(n >= C+1)) {
        std::cout << "Erro: O número total de passageiros deve ser maior ou igual a C+1.\n";
        return false;
    }
    
    if (!(m > 0 && m < 6)) {
        std::cout << "Erro: O número de carros deve ser maior que 0 e menor que 6.\n";
        return false;
    }
    
    if (!(m*C < n)) {
        std::cout << "Erro: O número total de passageiros deve ser maior que m*C.\n";
        return false;
    }
    
    return true;
}

struct montanha_russsa {
    uint16_t passageiros_embarcados = 0;    // Número de passageiros embarcados na montanha russa
    uint16_t passageiros_fila = 0;          // Número de passageiros na fila da montanha russa
    uint16_t capacidade_carro = 0;          // Capacidade máxima de um carro
    uint16_t carro_atual = 0;               // Carro atual
    uint16_t numero_carros = 0;             // Número total de carros
  
    std::mutex mtx_acao;
    std::condition_variable cv_passageiros;
    std::condition_variable cv_carros;
};

void montanha_russa_init(montanha_russsa &mr, int capacidade, int passageiros, int carros) {
    mr.capacidade_carro = capacidade;
    mr.passageiros_fila = passageiros;
    mr.numero_carros = carros;
}


void carro(uint16_t id, montanha_russsa &mr) {
    while (mr.passageiros_fila > 0) {
        // Tenta pegar os passageiros na fila
        std::unique_lock<std::mutex> lock(mr.mtx_acao);
        mr.cv_carros.notify_one();
        // Aguarda o embarque dos passageiros
        while (mr.passageiros_fila < mr.capacidade_carro) {
            mr.cv_passageiros.wait(lock);
            std::cout << "Carro " << id << " aguardando os passageiros embarcarem." << mr.passageiros_fila << "/" << mr.capacidade_carro<<"\n";
        }
        // Carro cheio, pode sair
        std::cout << "Carro " << id << " saiu com " << mr.passageiros_fila << " passageiros.\n";
        // Aguarda...
        std::this_thread::sleep_for(std::chrono::seconds(2));
        // Realiza o desembarque
        mr.passageiros_embarcados = 0;
        mr.cv_passageiros.notify_all();
        std::cout << "Carro " << id << " desembarcou.\n";

    }
}

void passageiro(uint16_t id, montanha_russsa &mr) {
    // Tenta embarcar no carro
    std::cout << "Passageiro " << id << " tentando embarcar no carro.\n";
    std::unique_lock<std::mutex> lock(mr.mtx_acao);
    // Aguarda o carro chegar
    while (mr.passageiros_embarcados <= mr.capacidade_carro) {
        std::cout << "Passageiro " << id << " aguardando o carro chegar.\n";
        mr.cv_carros.wait(lock);
    }
    // Embarca no carro
    std::cout << "Passageiro " << id << " embarcou no carro.\n";
    mr.passageiros_embarcados++;
    mr.passageiros_fila--;
    mr.cv_passageiros.notify_one();

}


int main () {
    int C = 0; // Capcidade máxima de passageiros do carro
    int n = 0; // Número total de passageiros;
    int m = 0; // Número total de carros.
    
    // Entradas do usuário
    std::cout << " - Digite o número de carros (m > 0 e m < 6): ";
    std::cin >> m;
    
    std::cout << " - Digite a capacidade máxima de passageiros dos carros (C > 0): ";
    std::cin >> C;
    
    std::cout << " - Digite o número total de passageiros (n >= " << C+1 << " e n > " << m*C << ": ";
    std::cin >> n;
    
    // Validação da entrada
    if (validate_user_input(C, n, m)) {
        std::thread carros[m];
        std::thread passageiros[n];
        montanha_russsa mr;
        montanha_russa_init(mr, C, n, m);

        // Criação das threads dos carros
        for (size_t i=0; i < m; ++i) {
            std::thread thread(&carro, i, std::ref(mr));
            carros[i] = std::move(thread); 
        }

        // Criação das threads dos passageiros
        for (size_t i=0; i < n; ++i) {
            std::thread thread(&passageiro, i, std::ref(mr));
            passageiros[i] = std::move(thread); 
        }

        // Aguarda threads dos passageiros
        for (size_t i=0; i < n; ++i) {
            passageiros[i].join();
        }

        // Aguarda threads dos carros
        for (size_t i=0; i < m; ++i) {
            carros[i].join();
        }
    }
    return 0;
}


