using System.Collections.Concurrent;

namespace ospf
{
    class Router(string name, Network net)
    {
        private readonly Network network = net;
        private int OwnSequenceNumber = 0;
        public bool Disabled = false;
        public string Name = name;
        public HashSet<int> ActivePorts = [];
        public Dictionary<string, (int linkCost, DateTime lastSeen)> Neighbors = [];
        public Dictionary<string, (string nextHop, int totalCostMs)> Routes = [];
        public Dictionary<string, Dictionary<string, int>> Topology = [];
        public Dictionary<string, int> LatestSequences = [];
        public BlockingCollection<Packet> Inbox = [];

        public void SendPacket(int port, Packet packet)
        {
            network.Medium.Add((this, port, packet));
        }

        public void Run()
        {
            DateTime nextHello = DateTime.UtcNow;

            while (!Disabled)
            {
                if (Inbox.TryTake(out Packet? packet, Constants.pollingIntervalMs))
                {
                    switch (packet.Type)
                    {
                        case PacketType.Hello:
                            ProcessHello((HelloPacket)packet);
                            break;
                        case PacketType.Lsa:
                            ProcessLsa((LsaPacket)packet);
                            break;
                    }
                }

                if (DateTime.UtcNow >= nextHello)
                {
                    CheckDeadNeighbors();
                    SendHello();
                    nextHello = DateTime.UtcNow.AddSeconds(Constants.HelloIntervalSeconds);
                }
            }
        }

        private void CheckDeadNeighbors()
        {
            foreach (var neighbor in Neighbors.ToList())
            {
                if ((DateTime.UtcNow - neighbor.Value.lastSeen).TotalSeconds > Constants.NeighborAbsenceThresholdSeconds)
                {
                    Neighbors.Remove(neighbor.Key);
                    SendLSA();
                }
            }
        }

        private void SendHello()
        {
            foreach (int port in ActivePorts)
            {
                Packet packet = new HelloPacket(Name);
                SendPacket(port, packet);
            }
        }

        private void ProcessHello(HelloPacket packet)
        {
            int costMs = (int)(DateTime.UtcNow - packet.Timestamp).TotalMilliseconds;

            bool changed =
                !Neighbors.TryGetValue(packet.Source, out var old) ||
                Math.Abs(old.linkCost - costMs) > Constants.CostChangeThresholdMs;

            Neighbors[packet.Source] = (costMs, DateTime.UtcNow);

            if (changed)
            {
                SendLSA();
            }
        }

        private void SendLSA()
        {
            OwnSequenceNumber++;

            var lsa = new LsaPacket(
                Name,
                OwnSequenceNumber,
                Neighbors.ToDictionary(n => n.Key, n => n.Value.linkCost)
            );

            foreach (int port in ActivePorts)
            {
                SendPacket(port, lsa);
            }
        }

        private void ProcessLsa(LsaPacket packet)
        {
            if (LatestSequences.TryGetValue(packet.Origin, out int oldSeq) &&
                oldSeq >= packet.SequenceNumber)
            {
                return;
            }

            LatestSequences[packet.Origin] = packet.SequenceNumber;
            Topology[packet.Origin] = new Dictionary<string, int>(packet.Links);

            RecalculateRoutes();
            foreach (int port in ActivePorts)
            {
                SendPacket(port, packet);
            }
        }

        private void RecalculateRoutes()
        {
            //djikstra to compute routes from topology
            //var dist = new Dictionary<string, int>();
            //var prev = new Dictionary<string, string?>();
            //var pq = new SortedSet<(int cost, string node)>();

            //foreach (var node in Topology.Keys)
            //{
            //    dist[node] = int.MaxValue;
            //    prev[node] = null;
            //}

            //dist[Name] = 0;
            //pq.Add((0, Name));

            //while (pq.Count > 0)
            //{
            //    var (cost, u) = pq.Min;
            //    pq.Remove(pq.Min);

            //    foreach (var (v, edgeCost) in Topology[u])
            //    {
            //        int newCost = cost + edgeCost;

            //        if (newCost < dist[v])
            //        {
            //            pq.Remove((dist[v], v));
            //            dist[v] = newCost;
            //            prev[v] = u;
            //            pq.Add((newCost, v));
            //        }
            //    }
            //}

            //Routes.Clear();

            //foreach (var node in dist.Keys)
            //{
            //    if (node == Name || dist[node] == int.MaxValue)
            //        continue;

            //    string nextHop = node;
            //    while (prev[nextHop] != Name)
            //        nextHop = prev[nextHop];

            //    Routes[node] = (nextHop, dist[node]);
            //}
        }
    }
}
