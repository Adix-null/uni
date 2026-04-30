namespace ospf
{    class Link
    {
        public Link(Router router1, int port1, Router router2, int port2, int costMs)
        {
            r1 = router1;
            r1.ActivePorts.Add(port1);
            this.port1 = port1;
            r2 = router2;
            r2.ActivePorts.Add(port2);
            this.port2 = port2;
            this.costMs = costMs;
        }

        public Router r1;
        public int port1;
        public Router r2;
        public int port2;
        public int costMs;
    }
}
