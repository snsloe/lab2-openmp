#!/bin/bash

RESULTS_FILE="experiment_results.csv"
echo "N,Threads,Seq_Time,WaveNodes_Time,WaveBlocks_Time" > $RESULTS_FILE

# чтобы не ждать вечность, возьмем размеры сетки поменьше (от 50 до 200).
for N in 50 100 150 200; do # размеры сетки
    echo "Running for N=$N..."
    for T in 1 2 4 8; do # кол-во потоков
        # пуск и передача N и B (=16)
        OUTPUT=$(OMP_NUM_THREADS=$T ./dirichlet $N 16)
        
        # время берём с awk и grep
        SEQ_TIME=$(echo "$OUTPUT" | grep "Sequential:" | awk '{print $2}')
        WAVE_NODES_TIME=$(echo "$OUTPUT" | grep "WaveNodes:" | awk '{print $2}')
        WAVE_BLOCKS_TIME=$(echo "$OUTPUT" | grep "WaveBlocks:" | awk '{print $2}')
        
        # запись в файл
        echo "$N,$T,$SEQ_TIME,$WAVE_NODES_TIME,$WAVE_BLOCKS_TIME" >> $RESULTS_FILE
        echo "  Threads=$T done."
    done
done

echo "Done! Результаты $RESULTS_FILE"