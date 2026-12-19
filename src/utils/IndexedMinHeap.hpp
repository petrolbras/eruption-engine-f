#pragma once
// Fila de prioridade minima indexada: cada item aparece no maximo uma vez, e um
// vetor de posicoes (pos[item] = indice no heap, ou -1) da alca O(1) para
// DecreaseKey. Heap implicito d-ario em vetor (sem ponteiros): o estudo de
// Larkin/Sen/Tarjan (ALENEX 2014) acha os heap d-ario implicitos (d=4) os mais
// rapidos em busca em grafos. O chamador mantem os itens como inteiros densos
// em [0, capacity).
#include <cstddef>
#include <utility>
#include <vector>

namespace eruption {

template<typename Key, typename Item, int D = 4>
class IndexedMinHeap {
public:
    explicit IndexedMinHeap(std::size_t capacity) : m_pos(capacity, -1) {}

    // Adiciona um item NOVO (que nao esta no heap). Precondicao: !contains(item).
    void insert(Key key, Item item) {
        m_a.push_back({key, item});
        m_pos[item] = int(m_a.size()) - 1;
        siftUp(int(m_a.size()) - 1);
    }

    // Baixa a chave de um item ja' no heap (newKey < chave atual).
    // Precondicao: contains(item) e newKey menor que a chave atual.
    void decreaseKey(Item item, Key newKey) {
        int i = m_pos[item];
        m_a[i].first = newKey;
        siftUp(i);
    }

    // Remove e devolve a entrada de menor chave.
    std::pair<Key, Item> popMin() {
        std::pair<Key, Item> top = m_a[0];
        m_pos[top.second] = -1;               // este item saiu do heap
        auto last = m_a.back();
        m_a.pop_back();
        if (!m_a.empty()) {
            m_a[0] = last;                    // ultimo vai para a raiz
            m_pos[last.second] = 0;
            siftDown(0);
        }
        return top;
    }

    bool contains(Item item) const { return m_pos[item] >= 0; }
    bool empty() const { return m_a.empty(); }
    std::size_t size() const { return m_a.size(); }

private:
    std::vector<std::pair<Key, Item>> m_a;    // o heap: arvore implicita no vetor
    std::vector<int> m_pos;                   // pos[item] = indice em m_a, ou -1

    void siftUp(int i) {
        int child = i;
        while (child > 0) {
            int parent = (child - 1) / D;
            if (!(m_a[child].first < m_a[parent].first)) break; // pai ja' <= filho
            std::swap(m_a[parent], m_a[child]);
            m_pos[m_a[child].second] = child;   // elemento que desceu
            m_pos[m_a[parent].second] = parent; // elemento que subiu
            child = parent;
        }
    }

    void siftDown(int i) {
        int n = int(m_a.size());
        while (true) {
            int best = i;
            int lo = D * i + 1, hi = D * i + D + 1; // filhos D*i+1 .. D*i+D
            for (int c = lo; c < hi && c < n; ++c)
                if (m_a[c].first < m_a[best].first) best = c;
            if (best == i) break;
            std::swap(m_a[i], m_a[best]);
            m_pos[m_a[best].second] = best;
            m_pos[m_a[i].second] = i;
            i = best;
        }
    }
};

} // namespace eruption