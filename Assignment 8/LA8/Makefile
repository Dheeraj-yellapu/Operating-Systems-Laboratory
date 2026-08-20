compile:
	g++ -Wall -c genvector.cpp -o genvector
	g++ -Wall -pthread -o manager manager.cpp genvector

run: compile
	@echo "Running with 8, 16, 32 threads..."
	@echo "Output will be saved to output1.txt"
	./manager 8 16 32 > output1.txt

demorun: compile
	@echo "Running with 5, 15, 25 threads..."
	@echo "Output will be saved to output2.txt"
	./manager 5 15 25 > output2.txt

clean:
	@echo "Cleaning up..."
	rm -f manager genvector output1.txt output2.txt
