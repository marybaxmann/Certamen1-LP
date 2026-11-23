maquina PruebaMulti {
    alfabeto { '00', '11', '_' }
    estados { q0, qA }
    inicial: q0;
    finales: { qA };

    transiciones {
        q0, '00' -> qA, '11', QUIETO;
    }
}