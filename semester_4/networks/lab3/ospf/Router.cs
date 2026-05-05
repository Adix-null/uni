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
        public List<string> Logs = [];

        public void SendPacket(int port, Packet packet)
        {
            network.Medium.Add((this, port, packet));
            Logs.Add($"Sent {packet.Type} packet to port {port} at {DateTime.UtcNow} from {packet.Source}; Seq num {OwnSequenceNumber}");
        }

        public void Run()
        {
            DateTime nextHello = DateTime.UtcNow;

            while (!Disabled)
            {
                if (Inbox.TryTake(out Packet? packet, Constants.PollingIntervalMs))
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
            Logs.Add($"Received HELLO from {packet.Source} at {DateTime.UtcNow}");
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
            Logs.Add($"Received LSA from {packet.Source} at {DateTime.UtcNow} with seq num {packet.SequenceNumber}");
            if (LatestSequences.TryGetValue(packet.Origin, out int oldSeq) &&
                oldSeq >= packet.SequenceNumber)
            {
                return;
            }

            LatestSequences[packet.Origin] = packet.SequenceNumber;
            Topology[packet.Origin] = new Dictionary<string, int>(packet.Links);

            ComputeRoutes();
            foreach (int port in ActivePorts)
            {
                SendPacket(port, packet);
            }
        }

        private void ComputeRoutes()
        {
            //cheapest known cost from this router to node
            Dictionary<string, int> dist = [];
            var firstHop = new Dictionary<string, string>();
            // min heap: (cost, node)
            var priorityQueue = new SortedSet<(int cost, string node)>(
                Comparer<(int cost, string node)>.Create((a, b) =>
                    a.cost != b.cost ? a.cost.CompareTo(b.cost) : string.Compare(a.node, b.node, StringComparison.Ordinal)
                )
            );

            dist[Name] = 0;
            priorityQueue.Add((0, Name));

            //begin from neighbor routers
            foreach (var (neighbor, (cost, _)) in Neighbors)
            {
                dist[neighbor] = cost;
                firstHop[neighbor] = neighbor;
                priorityQueue.Add((cost, neighbor));
            }

            while (priorityQueue.Count > 0)
            {
                var (costU, u) = priorityQueue.Min;
                priorityQueue.Remove(priorityQueue.Min);

                if (!Topology.TryGetValue(u, out var links))
                    continue;

                foreach (var (v, edgeCost) in links)
                {
                    if (v == Name) continue;

                    int newCost = dist[u] + edgeCost;
                    if (!dist.TryGetValue(v, out int oldCost) || newCost < oldCost)
                    {
                        if (dist.ContainsKey(v))
                            priorityQueue.Remove((oldCost, v));

                        dist[v] = newCost;

                        firstHop[v] = (u == Name) ? v : firstHop[u];
                        priorityQueue.Add((newCost, v));
                    }
                }
            }


            var newRoutes = new Dictionary<string, (string nextHop, int totalCostMs)>();
            foreach (var (dest, cost) in dist)
            {
                if (dest == Name) continue;
                if (firstHop.TryGetValue(dest, out string? hop))
                    newRoutes[dest] = (hop, cost);
            }

            Routes = newRoutes;
        }
    }
}
