class Semaphore {
    private:
        int rs;                      // Resource count (number of available forks)
        mutex m;                      // Protects shared variable 'rs'
        condition_variable cv;        // Makes threads wait efficiently
    
    public:
        // Set initial number of resources
        void set(int i) {
            rs = i;
        }
    
        // Signal (release a resource)
        void signal() {
            unique_lock<mutex> lock(m);
            rs++;                  // increase available resources
            cv.notify_one();       // wake one waiting thread
        }
    
        // Wait (acquire a resource)
        void wait() {
            unique_lock<mutex> lock(m);
            cv.wait(lock, [&] { return rs > 0; });  // wait until a resource is available
            rs--;                  // take one resource
        }
    };
    class DiningPhilosophers {
        mutex m;                     // Protects fork acquisition to avoid race conditions
    public:
        Semaphore fork[5];            // 5 forks, one per philosopher
    
        DiningPhilosophers() {
            for(int i = 0; i < 5; ++i)
                fork[i].set(1);      // each fork is initially available
        }
    
        void wantsToEat(int philosopher,
                        function<void()> pickLeftFork,
                        function<void()> pickRightFork,
                        function<void()> eat,
                        function<void()> putLeftFork,
                        function<void()> putRightFork) {
    
         
            fork[philosopher].wait();             // pick left fork
            fork[(philosopher + 1) % 5].wait();   // pick right fork
            
            // Perform actions
            pickLeftFork();
            pickRightFork();
            eat();
            putLeftFork();
            putRightFork();
    
            // Release forks
            fork[philosopher].signal();
            fork[(philosopher + 1) % 5].signal();
        }
    };

    