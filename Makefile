cdx:
	gcc main.c -ocodexion
	.\codexion.exe $(ARGS)
pq:
	gcc pq_test.c -opq
	.\pq.exe

lab:
	gcc lab.c -olab
	.\lab.exe

clean:
	rm -rf *.exe