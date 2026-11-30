subrutina saltar(n) {
    estados { s0, s1 }
    inicial: s0;
    finales: { s1 };
    transiciones {
        s0, '0' -> s1, '0', DER;
        s0, '1' -> s1, '1', DER;
    }
}

maquina InvertirTercero {
    alfabeto { '0', '1', '_' }
    estados { q0, q1, qA }
    inicial: q0;
    finales: { qA };
    transiciones {
        q0 -> saltar(2) -> q1;
        q1, '0' -> qA, '1', QUIETO;
        q1, '1' -> qA, '0', QUIETO;
    }
}