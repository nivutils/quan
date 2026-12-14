obj/main.o: src/main.c src/tokens.h src/dynamic_array.h
	gcc --std=c23 -Wall -c $< -o $@

obj/tokens.o: src/tokens.c src/tokens.h src/dynamic_array.h
	gcc --std=c23 -Wall -c $< -o $@

quan: obj/main.o obj/tokens.o
	gcc $^ -o $@

run: quan
	./quan syntax.quan