obj/main.o: src/main.c
	gcc --std=c23 -Wall -c $< -o $@

quan: obj/main.o
	gcc $^ -o $@

run: quan
	./quan syntax.quan