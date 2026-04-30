using System.Collections.Concurrent;

namespace ospf
{
    public static class Constants
    {
        public static readonly int MaxSequenceNumber = 1000000;
        public static readonly int HelloIntervalSeconds = 5;
        public static readonly int LsaFloodIntervalSeconds = 10;
        public static readonly int pollingIntervalMs = 250;
        public static readonly int NeighborAbsenceThresholdSeconds = 15;
        public static readonly int CostChangeThresholdMs = 50;
    }

    public enum PacketType
    {
        Hello = 0,
        Lsa = 1
    }
    public enum CLIMode
    {
        Base = 0,
        Router = 1,
        Interface = 2,
        Link = 3
    }


    abstract class Packet(string source, PacketType type)
    {
        public DateTime Timestamp = DateTime.UtcNow;
        public string Source = source;
        public PacketType Type = type;
    }

    class HelloPacket(string source) : Packet(source, PacketType.Hello)
    {

    }

    class LsaPacket(string origin, int sequenceNumber, Dictionary<string, int> links)
    : Packet(origin, PacketType.Lsa)
    {
        public string Origin = origin;
        public int SequenceNumber = sequenceNumber;
        public Dictionary<string, int> Links = links;
    }


    class Program
    {
        static void Main()
        {
            Network net = new();
            Task.Run(net.Monitor);

            net.AddRouter("A");
            net.AddRouter("B");
            net.AddRouter("C");
            net.AddRouter("D");
            net.AddRouter("E");

            net.AddLink("A", 1, "B", 1, 10);
            net.AddLink("A", 2, "C", 1, 10);
            net.AddLink("B", 2, "C", 2, 30);
            net.AddLink("D", 1, "E", 1, 100);

            CLIMode mode = CLIMode.Base;
            string? routerName = null;
            int? intf = null;


            while (true)
            {
                switch (mode)
                {
                    case CLIMode.Base:
                        Console.Write(">");
                        break;
                    case CLIMode.Router:
                        Console.Write($"{routerName}>");
                        break;
                    case CLIMode.Interface:
                        Console.Write($"{routerName}:{intf}>");
                        break;
                    case CLIMode.Link:
                        Console.Write($"link");
                        break;
                }

                var t = net;
                string[] inputArgs = Console.ReadLine()!.Split(' ');

                if (mode == CLIMode.Base)
                {
                    if (inputArgs[0] == "conf")
                    {
                        if (net.routers.All(r => r.Name != inputArgs[1]))
                        {
                            //Console.WriteLine($"Router with the name {inputArgs[1]} not found");
                            net.AddRouter(inputArgs[1]);
                            continue;
                        }
                        mode = CLIMode.Router;
                        routerName = inputArgs[1];
                    }
                    else if (inputArgs[0] == "link")
                    {

                        mode = CLIMode.Link;
                    }
                    else if (inputArgs[0] == "show" && inputArgs[1] == "routers")
                    {
                        Console.WriteLine("Name | Status");
                        Console.WriteLine(new string('-', 20));
                        foreach (var r in net.routers)
                        {
                            Console.WriteLine($"{r.Name, -4} | {(r.Disabled ? "Disabled" : "Active")}");
                        }
                    }
                    else if (inputArgs[0] == "show" && inputArgs[1] == "links")
                    {
                        Console.WriteLine("Router1 | Port1 | Router2 | Port2 | Cost");
                        Console.WriteLine(new string('-', 50));
                        foreach (var l in net.links)
                        {
                            Console.WriteLine($"{l.r1.Name, -7} | {l.port1, -5} | {l.r2.Name, -7} | {l.port2, -5} | {l.costMs}");
                        }
                    }
                    else if (inputArgs[0] == "help")
                    {
                        string help = File.ReadAllText($"{Directory.GetParent(Environment.CurrentDirectory)!.Parent!.Parent!.FullName}/help.txt");
                        Console.WriteLine(help);
                    }
                    else if (inputArgs[0] == "quit" || inputArgs[0] == "exit")
                    {
                        net.routers.ForEach(r => r.Disabled = true);
                        break;
                    }
                    else
                    {
                        Console.WriteLine("Unrecognized command. Type 'help' for a list of commands");
                    }
                }
                else if (mode == CLIMode.Router)
                {
                    Router router = net.routers.Find(r => r.Name == routerName)!;
                    if (inputArgs[0] == "show" && inputArgs[1] == "neighbors")
                    {
                        Console.WriteLine("Name | last seen            | link cost");
                        Console.WriteLine(new string('-', 46));
                        foreach (var n in router.Neighbors)
                        {
                            Console.WriteLine($"{n.Key, -4} | {n.Value.lastSeen} | {n.Value.linkCost}");
                        }
                    }
                    else if (inputArgs[0] == "show" && inputArgs[1] == "routes")
                    {
                        Console.WriteLine("Name | next hop            | total cost");
                        Console.WriteLine(new string('-', 46));
                        foreach (var n in router.Routes)
                        {
                            Console.WriteLine($"{n.Key,-4} | {n.Value.nextHop} | {n.Value.totalCostMs}");
                        }
                    }
                    else if (inputArgs[0] == "shutdown")
                    {
                        Console.WriteLine($"Shutting down router {routerName}");
                        router.Disabled = true;
                    }
                    else if (inputArgs[0] == "no" && inputArgs[1] == "shutdown")
                    {
                        Console.WriteLine($"Starting up router {routerName}");
                        router.Disabled = false;
                    }
                    else if (inputArgs[0] == "delete")
                    {
                        Console.WriteLine($"Deleting router {routerName}");
                        net.RemoveRouter(router.Name);
                        mode = CLIMode.Base;
                        routerName = null;
                    }
                    else if (inputArgs[0] == "exit")
                    {
                        mode = CLIMode.Base;
                        routerName = null;
                    }
                    else
                    {
                        Console.WriteLine("Unrecognized command. Type 'help' for a list of commands");
                    }
                }
                

            }

            
        }
    }
}

